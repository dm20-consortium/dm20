"""Run in an isolated network and working directory with a private test DB."""
import contextlib
import itertools
import os
from pathlib import Path
import signal
import socket
import stat
import struct
import subprocess as sp
import sys
import time

import yaml

build, configs = map(Path, sys.argv[1:])
driver = build / 'tests/sid/sid_change_test'
mes = build / 'apl/dm2mes/bin/dm2mes'
server = build / 'is/bin/dm2is_udp'
root = Path(__file__).resolve().parents[3]
schema = yaml.safe_load((root / 'docs/yamls/object_info.yaml').read_text())['message']
fields = schema['body']['item']['fields']
types = dict(uint8='B', int8='b', uint16='H', int16='h', uint32='I',
             int32='i', uint64='Q', int64='q')
body = struct.Struct('!' + ''.join(types[t] for t in fields.values()))
sequence = itertools.count(1)
large = 9223372036854817803


def wait(predicate, what):
    for _ in range(160):
        if predicate():
            return
        time.sleep(.05)
    raise TimeoutError(what)


def request(conf, sid, code=0):
    result = sp.run([driver, '-d', conf, '-s', str(sid)], capture_output=True,
                    text=True, timeout=3)
    assert result.returncode == code, (sid, result)
    print('driver', repr(sid), result.returncode, result.stdout.strip(), result.stderr.strip())


@contextlib.contextmanager
def process(args, log):
    with log.open('x') as out:
        p = sp.Popen(args, stdout=out, stderr=sp.STDOUT)
        print('pid', p.pid, os.readlink('/proc/%d/exe' % p.pid))
        try:
            yield p
        finally:
            if p.poll() is None:
                p.send_signal(signal.SIGINT)
            try:
                p.wait(timeout=6)
            except sp.TimeoutExpired:
                p.kill()
                p.wait()
            print(args[0].name, 'exit', p.returncode)
            assert p.returncode == 0


def packet():
    i = next(sequence)
    values = {key: 0 if key.startswith('information_source_list_') else 1 for key in fields}
    values.update(object_id=99999, time=620002823524 + i, revision=1)
    header = bytes([0, 8, 1, i, 1, 1, 1])
    with socket.socket(socket.AF_INET, socket.SOCK_DGRAM) as udp:
        udp.sendto(header + body.pack(*values.values()), ('127.0.0.1', 54345))
    return list(values.values())


def scenario(name, conf, first=False, enabled=True):
    endpoint = conf / 'fd/SEC_IS_FD'
    original = (conf / 'dm2.conf').read_bytes()
    assert not endpoint.exists()
    log = Path(name + '.is.log')
    rows = Path(name + '.csv')
    with process([server, '-d', conf], log) as p:
        wait(lambda: endpoint.is_socket() and ':54345' in sp.check_output(
            ['ss', '-lun'], text=True), 'IS / UDPDMI not ready')
        assert stat.S_IMODE(endpoint.stat().st_mode) == 0o600
        assert endpoint.stat().st_uid == os.geteuid()
        assert 'libudp_dmi_receiver_wrapper.so' in Path('/proc/%d/maps' % p.pid).read_text()
        with process([mes, '-r', '-S', 'object_info_0_8_1'], rows):
            wait(lambda: 'MASTER object_info_0_8_1' in log.read_text(), 'MES subscription')
            time.sleep(.3)
            count = 0

            def verify(values, expected):
                nonlocal count
                count += 1
                wait(lambda: rows.read_text().count('\n') >= count, 'UDP row')
                row = rows.read_text().splitlines()[count-1].split(',', 87)
                print(name, count, values[1], expected, row[0], row[-1])
                assert len(row) == 88 and int(row[0]) in expected, row
                assert list(map(int, row[1:87])) == values[1:87], row
                assert row[-1] == '[0,0,0,0]', row[-1]

            def change(sid):
                marker = f'INFO StationIdReceiver - Station ID request applied: SID={sid}\n'
                before = log.read_text().count(marker)
                request(conf, sid)
                wait(lambda: log.read_text().count(marker) == before + 1, 'SID update')

            verify(packet(), {10001 if enabled else 99999})
            if first:
                for sid in (20001, large, large):
                    change(sid)
                    verify(packet(), {sid})
                for length in (0, 7, 9, 128):
                    with socket.socket(socket.AF_UNIX, socket.SOCK_DGRAM) as raw:
                        raw.sendto(bytes(length), str(endpoint))
                    wait(lambda: 'Invalid SEC_IS_FD length: %d' % length in log.read_text(),
                         'bad length')
                    verify(packet(), {large})
                old = sp.run([mes, '-o', 'insert 9988776655'], timeout=6,
                             stdout=sp.PIPE, stderr=sp.STDOUT)
                print('legacy query via MES', old.returncode)
                wait(lambda: 'ParseException' in log.read_text() and '9988776655' in log.read_text(),
                     'IS rejection of legacy request')
                verify(packet(), {large})
                for reserved in (0, 90000000):
                    marker = 'Reserved SID rejected'
                    before = log.read_text().count(marker)
                    request(conf, reserved)
                    wait(lambda: log.read_text().count(marker) == before + 1, 'reserved SID')
                    verify(packet(), {large})
                for sid in (1, 123456789, 2**64-1, 30001):
                    change(sid)
                    verify(packet(), {sid})
                marker = 'Station ID request applied'
                before = log.read_text().count(marker)
                for sid in range(29992, 30002):
                    request(conf, sid)
                wait(lambda: log.read_text().count(marker) == before + 10, 'burst updates')
                verify(packet(), {30001})
                batch = []
                for sid in range(30002, 30012):
                    batch.append((packet(), {sid-1, sid}))
                    change(sid)
                for values, allowed in batch:
                    verify(values, allowed)
                verify(packet(), {30011})
            if not enabled:
                change(20001)
                verify(packet(), {99999})
            time.sleep(.2)
            assert len(rows.read_text().splitlines()) == count
    assert not endpoint.exists()
    assert original == (conf / 'dm2.conf').read_bytes()


conf = configs / 'sid'
assert not (conf / 'fd/SEC_IS_FD').exists()
request(conf, 20001, 1)
for bad in ('', '-1', '+1', '1x', ' 1', '18446744073709551616'):
    request(conf, bad, 2)
scenario('live', conf, first=True)
scenario('restart', conf)
scenario('disabled', configs / 'sid-none', enabled=False)
print('PASS')
