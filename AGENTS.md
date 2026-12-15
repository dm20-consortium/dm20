# DM2.0 開発ガイド

このリポジトリ全体に適用する。以下のコマンドは、特記がない限りリポジトリ直下から実行する。

## 作業の進め方

- 作業前に `git status --short --branch` と関連ファイルの差分を確認し、既存の変更を保持する。
- 変更対象の makefile、呼び出し元、対応するテストを確認する。既存のインデント、改行形式、命名に合わせ、無関係な整形を避ける。
- C++ の規格はモジュールごとの makefile と `dm2/common.mk` に従う。環境によって C++14 と C++17 が切り替わる箇所がある。
- 不具合修正では可能な範囲で再現ケースを追加し、修正前後の結果を比較する。報告には変更点、検証コマンド、結果、未確認の範囲を含める。

## 変更の影響範囲

| 対象 | 主な役割と確認先 |
|---|---|
| `dm2/is` | `dm2is` がストリーム、クエリ、DB連携、転送を処理する。ユーザー定義関数は `dm2/conf/is_func` にある。 |
| `dm2/cs` | `dm2cs_send` が外部へ送信し、`dm2cs_recv` が外部から受信する。両方向を確認する。 |
| `dm2/apl/dm2mes` | `dm2mes` が `dmClientLib` 経由でISにデータを投入・購読する。 |
| `dm2/csLib`、`dm2/commonLib` | CSはcsLibにリンクする。ISとMESはcommonLibのdm2SocketInterfaceにリンクする。 |
| `dm2/secLib` | IS、CS、MESがリンクするセキュリティ処理。 |
| `dm2/tupleLib`、`dm2/proto` | タプルとProtobuf定義。変更時はIS、MES、クライアントやDMIの利用箇所を確認する。 |
| `dmi/`、`viewer/`、`deploy/k3s/` | 外部連携、Webビューア、デプロイ。各コンポーネントの設定と手順を確認する。 |

**csLibの共有ソースに注意する。** `dm2/commonLib/makefile` の `CSLIB_SOURCES` はcsLibの一部を直接コンパイルする。該当するソケット処理や共有ヘッダを変更したら、csLib、CS、commonLib、IS、MESをまとめて再ビルドする。静的ライブラリの変更が実行ファイルに再リンクされたことも確認する。

## ビルド

ホストの依存関係は [ホストビルド手順](dm2/docs/host_build_install.md) を参照する。全体ビルドは `make -C dm2 all` を使う。順序は [上位makefile](dm2/makefile) と [protoのmakefile](dm2/proto/makefile) に従う。

```text
secLib → csLib → cs → commonLib → proto/api → proto/is
→ tupleLib → dmClientLib → is → apl/dm2mes → conf/is_func
```

依存物が揃っていれば `make -C dm2/is all` などで個別にビルドできる。部分ビルドの対象は次のとおり。

| コマンド | 処理 |
|---|---|
| `make -C dm2 cslink` | csLib、commonLib、CS |
| `make -C dm2 csislink` | csLib、commonLib、CSとISの再リンク。MESは対象外 |
| `make -C dm2 islink` | tupleLibをビルドし、ISとMESを再リンク |
| `make -C dm2 apllink` | dmClientLibをビルドし、MESを再リンク |

DockerでDMIも含める場合は `bash build.bash 24.04` を使う。ホストへのインストールはシステムに影響するため、実行環境と依頼範囲を確認する。CIの手順は [.github/scripts/build.sh](.github/scripts/build.sh) を参照する。

## テスト

[Basic CI](.github/workflows/basic.yml) はインストール後に `dm2/` からテストを実行する。シナリオはPATH上の実行ファイルを起動するため、`command -v dm2is dm2mes` などで今回のビルドが使われることを確認する。既存プロセスとの競合と同名ログの上書きにも注意する。

```bash
# IS・MESの基本送受信を単独で確認
(cd dm2 && python3 tests/runner.py tests/scenarios/implemented/T001_basic_send_receive.yaml)

# Basic CIと同じ範囲
(cd dm2 && python3 tests/runner.py tests/scenarios/implemented)
```

`runner.py` は指定ディレクトリ直下の `*.yaml` だけを読む。対象ファイルがゼロでも成功し得るため、実行したケースを確認する。ワンショットクエリの検証時は `tests/scenarios/implemented/oneshot` を別途指定する。CS変更時はIS・MESの基本テストに加えて、対象の通信経路を検証する。

## 起動と通信の確認

[単一端末の例](example/command/01_dm2is_to_dm2mes/README.md) ではIS、受信MES、送信MESの順に起動する。[2端末の例](example/command/02_dm2is_to_dm2cs/README.md) ではSID、NIC、送信先一覧、転送クエリをテスト環境に合わせ、各端末でCSをISより先に起動する。各プロセスは別のターミナルで実行する。

```bash
dm2cs_send -d "$PWD/dm2/conf"  # 送信端末
dm2cs_recv -d "$PWD/dm2/conf"  # 受信端末
dm2is -d "$PWD/dm2/conf"       # 各端末
dm2mes -r -S object_info_0_8_1
dm2mes -S object_info_0_8_1 -d 100 < example/command/test_data/object_info_0_8_1/rows100.csv
```

IS・CSの `-d` は設定ディレクトリ、上記MESの `-d` は送信間隔を指定する。

### IS・CS間の通信

標準のローカル通信は `PF_UNIX` と `SOCK_DGRAM` を使う。宛先は [Socket.h](dm2/csLib/include/Socket.h) に定義される。両プロセスから同じ設定ディレクトリ配下のソケットを参照できることを確認する。

| 方向 | 宛先と受信側 | 主な処理経路 |
|---|---|---|
| IS → CS | `fd/CS_FD` を `dm2cs_send` がbind | TransferOperator → UdpSendInterface → ProcReceiver |
| CS → IS | `fd/IS_FD` を `dm2is` がbind | NwReceiver → ProcSender → UdpReceiveInterface → CsReceiver |

- 受信側のUdpProcServerは初期化時に既存ソケットを削除する。同じパスを使用中のプロセスがないか確認してから起動する。
- UDP切り替えは `dm2/csLib/source/socket/` のUdpClientとUdpServerを確認する。送信側は宛先IPとポート、受信側はインターフェースとポートが揃うとネットワークUDPを使う。
- SIDやヘッダを変更したら、送受信双方で `src_station_id`、`dst_station_id`、メッセージ種別、ペイロードの整合性と既存形式との互換性を確認する。

## Gitと非公開情報

- 完了前に `git diff --check`、`git status --short` と差分を確認する。コミットやpushは依頼された範囲で行う。
- ステージするファイルを明示し、`git diff --cached` を確認する。非公開レポート、認証情報、秘密鍵、実環境固有の設定やログを含めない。ローカル専用ファイルの除外を維持する。
- push前に対象ブランチとリモートを確認する。`git push --dry-run` で差分がない場合、実更新時のブランチ保護ルールの適用結果は確認できない。
