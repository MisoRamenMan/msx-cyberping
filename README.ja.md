# CYBERPING

[English](README.md) | **日本語**

バージョン 1.0.0

ESERAMair でつないだ MSX のネット環境を、雨の降るサイバーパンクな街の画面で見るアプリです。通信の速さ、接続の品質、IP アドレス、ルーターの機種などを 1 画面に出します。

![測定結果の画面](docs/screenshot.png)

（この説明書の画面は、PC 上のエミュレータで撮ったものです。数値・IP アドレス・ルーター名は試験用の値です）

## 動く環境

- **VRAM 128KB** の MSX2 / MSX2+ / MSX turbo R（SCREEN 7 を使います）
- Wi-Fi の設定が済んだ ESERAMair（TCP/IP UNAPI を使います）

| 構成 | 状態 |
|---|---|
| Sony HB-F1XV (MSX2+) + ESERAMair (FW v1.5) | 実機で確認済み |
| ほかの MSX2 / MSX2+ / turbo R | 動くはずですが、確認していません |
| ESERAMair 以外の TCP/IP UNAPI 対応カートリッジ | 確認していません |

## 使い方

ESERAMair のディスクに `CPING.BIN`・`CPING.DAT`・`CPING.BAS` の 3 つを入れ、そのドライブで BASIC から実行します。

```
RUN"CPING.BAS"
```

[ERA Launcher](https://github.com/MisoRamenMan/ERA-Launcher) のようなランチャーに登録して起動することもできます。実機で確認したのは、ERA Launcher からの起動です。

同じファイルを入れた 720KB のディスクイメージ `cyberping.dsk` も用意しています。中の `AUTOEXEC.BAS` が自動で動くのは、そのディスクが A: ドライブになったときだけです。このイメージからの起動は、実機ではまだ確認していません。

自分でローダーを書くときは `CLEAR 200,&H8FFF:BLOAD"CPING.BIN",R` にしてください。

起動すると測定が 1 回始まり、`DONE` と出たら終わりです。

## キー

| キー | 動作 |
|---|---|
| SPACE | もう一度測る |
| H | 測定の履歴（直近 8 回） |
| D | 接続の診断 |
| W | 見張り |
| I | 外部 IP を隠す / 出す |
| ESC | 小画面を閉じる / 終わる |

## 画面

- **接続品質:** ルーターへの PING 10 回の応答・ゆれ・損失から、0〜5 本で出します。**電波の強さではありません**（ESERAMair から電波の強さを読む方法がないため）。
- **下り / 上り:** 通信の速さ（KB/s）。街のビルの高さは、測っている間の速さの記録です。
- **規格:** 「802.11n 2.4GHz」は ESERAMair の仕様で、測った値ではありません。
- **機器:** ルーターの機種名。ルーターの UPnP が切ってあると出ません。
- **端末 / 中継 / 外部:** MSX 側の IP、ルーターの IP、インターネットから見た IP。
- **測定:** 測定先の拠点と、応答時間・損失。

### 履歴 (H)

![履歴の画面](docs/screenshot-history.png)

直近 8 回の測定です。同じディスクの `CPING.LOG` に残ります。IP アドレスは記録しません。

### 診断 (D)

![診断の画面](docs/screenshot-diagnosis.png)

本機 → 中継機（ルーター）→ 外部回線 → DNS → 測定先の順に調べ、つまずいた場所と、試すことを出します。画面は DNS を失敗させた例です。

### 見張り (W)

![見張りの画面](docs/screenshot-watch.png)

1 秒ごとに 1.1.1.1 へ PING を送り、直近 20 分をグラフにします。3 回続けて返事がないと「途切れ」と数えます。

## 知っておいてほしいこと

- 速さは MSX と ESERAMair を通した値で、お使いの回線そのものの速さではありません。
- 応答時間の細かさは約 17 ミリ秒（1 フレーム）です。
- 測定には Cloudflare の公開サーバー `speed.cloudflare.com` を、暗号化なしの HTTP で使います。1 回の通信量は最大で約 1.1MB です。Cloudflare とは関係のない、個人が作ったアプリです。
- 画面の写真を人に見せるときは、先に I キーで外部 IP を隠してください。

## ビルド

Windows で:

```powershell
.\build.ps1 -Test
```

`build\` に `CPING.BIN`・`CPING.DAT`・`cyberping.dsk` ができます。`-Test` を付けると Z80 エミュレータで 10 の場面を確かめ、画面を `build\shot-*.png` に書き出します。`-Real` を付けると、PC の回線で本当に通信する確認もします。配布用の zip は `.\tools\make-dist.ps1` で作ります。

## ライセンス

MIT License ([LICENSE](LICENSE))。漢字は[東雲フォント](http://openlab.jp/efont/)（Public Domain）です。同梱のアセンブラ sjasmplus は BSD 3-Clause ライセンスです ([THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md))。
