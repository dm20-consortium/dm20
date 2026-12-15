# ISのSID変更要求

dm2secからの呼び出し例。ヘッダは `dm2/commonLib/include/dm2SocketInterface` にある。リンク例は同じディレクトリの [makefile](makefile) を参照する。dmClientLibは不要。

```cpp
#include "StationIdChange.h"
#include <cerrno>
#include <cstdio>

int notifyIS(const std::string &confDir, unsigned long long sid)
{
    if (CS::requestStationIdChange(confDir, sid) == 0) return 0;
    const int error = errno;
    std::perror("requestStationIdChange");
    return error;
}
```

- ISの `-d` と同じディレクトリを指定する。末尾のスラッシュは省略可。宛先は `fd/SEC_IS_FD`。LinuxのAF_UNIX、SOCK_DGRAMで、1電文にホストバイト順のunsigned long longを8バイトだけ送る。同一ホスト用。ヘッダ、応答、再送なし。
- 戻り値0はカーネルが送信を受理したことを示す。ISの適用完了を保証しない。失敗時は-1でerrnoを参照する。未起動時のENOENT、キュー満杯時のEAGAIN、権限不足のEACCES、パス長超過のENAMETOOLONGなどを呼び出し側で扱う。
- ISの初期値はdm2.confのMY_STATION_ID。従来の起動オプション `-s` があれば優先する。変更はプロセス内限り。受信時に電文長・送信元UIDを検証し、適用後に新しいSIDをINFOレベルで記録する（例 `Station ID request applied: SID=20001`）。処理済みデータ、指定済みの数値宛先、既存のトランザクション識別子、CSの設定は更新しない。
- IS内蔵UDPDMIの受信時にはADD_SID_SCHEMAで指定した列を入力値にかかわらず現在のSIDで上書きする。1回のコールバックに含まれるタプルは同じSIDを使う。通常アプリや他のDMIの従来のゼロ補完は維持する。外部プロセス版のUDP受信アプリは一般アプリと同じ経路になる。
- ISとdm2secを同じ専用UIDで起動し、一般アプリには別UIDを割り当てる。ソケットは0600で、ISはカーネルのSCM_CREDENTIALSのUIDを自身の実効UIDと照合する。同一UIDの他プロセスを識別する機能はない。設定ディレクトリとfdは信頼できる所有者が管理し、第三者に置き換えを許さない。既存のIS_FDとCS_FDの権限は変えない。
- bind失敗時はエラーログを出しSID変更だけを無効にする。既存パスは削除しない。SIGINT・稼働中のSIGTERMで自身のソケットを片付ける。強制終了後に残った場合は所有者・稼働プロセス・使用状況を確認して対処する。

## ビルドと手動送信

リポジトリ直下で実行する例。初回は依存関係を準備し、専用の新しい作業コピーを使う。標準ビルドはUDPDMIが無効。内蔵版はMain.cppを再コンパイルして別名でリンクする。両ビルドを切り替えるときはコンパイルフラグが変わるためMain.oの使い回しに注意する。

```bash
make -C dm2 all
make -C dm2/tests/sid
make -C dm2/is USE_UDP_DMI=1 MODULE_NAME=dm2is_udp -W source/Main.cpp bin/dm2is_udp
export LD_LIBRARY_PATH="$PWD/dm2/commonLib/lib:$PWD/dm2/proto/is/lib:$PWD/dm2/proto/api/lib:/usr/local/lib"
./dm2/tests/sid/sid_change_test -d "$PWD/.dm2-test/conf/sid" -s 20001
./dm2/tests/sid/sid_change_test -d "$PWD/.dm2-test/conf/sid" -s 9223372036854817803
```

ドライバは10進数字のみを許可する。終了コードは送信成功0、送信失敗1、引数不正2。SID変更電文は0から18446744073709551615までを扱う。ISは新しい変更要求で特殊宛先の0（nearby）と90000000（グループ）を拒否する。送信自体は成功し得る。csLib/include/Struct.h の旧来の種別別範囲は現行ISで検証されず、仮名IDの上限には適用していない。

## 実UDPDMI結合テスト

[テストコード](test_sid.py) はPython 3、PyYAML、iproute2、IS内蔵のUDPDMI共有ライブラリとテスト用DBを使う。一般のDBやネットワークに接続しない分離環境で実行する。アサーションを有効にする。

1. Gitから除外した専用ディレクトリの下に `sid/` と `sid-none/` を用意する。必要な標準スキーマ、IS設定、ログ設定、ビルドした関数を用意し、fdは空にする。ログ出力先とDBを分離する。既存の設定は上書きしない。
2. 両方のdm2.confでMY_STATION_IDを10001に設定する。is_conf/system.confはsid側に `ADD_SID_SCHEMA= object_info_0_8_1.object_id` を設定し、sid-none側はこのキーを省く。転送先はループバックに限定し、転送クエリは置かない。
3. 両方のdmiConf.ymlに次を設定する。必要な共有ライブラリは `/usr/local/lib/libudp_dmi_receiver_wrapper.so` と送信用の `libudp_dmi_sender_wrapper.so`。受信はIS起動時に開始する。

```yaml
common:
  user: dm2sampleuser
  ipAddr: 127.0.0.1
dmi:
  udp:
    receiver:
      object_info:
        targetTable: object_info_0_8_1
        receptionPort: 54345
    sender: {}
```

4. リポジトリ直下でROOTとBUILDを絶対パスで指定する。BUILDはdm2を含むビルド先。専用DBを起動し、ループバックだけが有効な独立したネットワークと専用の/tmpを使う。使用中のプロセスやソケットがないことを確認し、実行ごとに新規ログディレクトリへ移動する。

```bash
timeout -k 5 100 python3 -u "$ROOT/dm2/tests/sid/test_sid.py" "$BUILD/dm2" "$ROOT/.dm2-test/conf"
```

テストはdocs/yamls/object_info.yamlの定義順でネットワークバイト順のUDPパケットを作り、127.0.0.1:54345へ送る。入力object_idは99999で固定し、timeで対応を照合する。受信MESの全88列、SID変更・再起動・未設定、不正長、通常クエリ経由の旧要求、プロセス終了を検証する。異常長の送信だけはPythonから直接行う。正規の変更は必ずC++ドライバを通す。
