# ESP32KlipperRemocon

[ESP32Klipper](https://github.com/pokibon3/ESP32Klipper)（pochitron2）のリモコンです。本体のアクセスポイント（`pochitron2`、`http://192.168.4.1`）に WiFi でつなぎ、Moonraker 互換 API で本体を操作します。

| フォルダ | ボード | 内容 |
| --- | --- | --- |
| [jc3248-remote/](jc3248-remote/) | Guition JC3248W535（3.5 インチ、ESP32-S3） | 本体と同じタッチ画面（5 つのタブ）、microSD、音。ESP-IDF |
| [cyd32-remote/](cyd32-remote/) | Sunton ESP32-2432S032C（3.2 インチ CYD、ESP32） | 同じタッチ画面、microSD、音。ESP-IDF |
| [sticks3-remote/](sticks3-remote/) | M5StickS3 | 印刷の開始・一時停止・再開・中止。PlatformIO |
| [components/plotter_remote/](components/plotter_remote/) | — | タッチ画面のリモコン共通：本体との通信（WebSocket）、WiFi、microSD のファイル、音 |
| [components/jc3248_sound/](components/jc3248_sound/) | JC3248W535 | スピーカー（I2S アンプ：BCLK 42、LRCLK 2、DOUT 41）。音量は menuconfig |
| [case/cyd32/](case/cyd32/) | ESP32-2432S032C | ケースの設計データ（SolidCraft の `.sc`、STL/3MF、画像） |
| `ESP32Klipper/` | — | サブモジュール。タッチ画面（`components/ui`）とボードの部品（`components/jc3248_board`、`components/cyd_board`）を使う |

## 用意するもの

```sh
git clone --recursive https://github.com/pokibon3/ESP32KlipperRemocon.git
cd ESP32KlipperRemocon
# Klipper 本家のソース（ESP32Klipper の klippy が使う）
git clone --depth 1 https://github.com/Klipper3d/klipper.git ESP32Klipper/third_party/klipper
```

- ESP-IDF v5.4.2（`. ~/esp/esp-idf-v5.4.2/export.sh`）：jc3248-remote、cyd32-remote
- PlatformIO：sticks3-remote

書き込み方と設定は各フォルダの README にあります。ビルドの出力は `build/` に置きます（git には入れません）。

ESP32Klipper 側の部品を新しくするときは `git -C ESP32Klipper pull origin main` の後、サブモジュールの参照をコミットします。

## ライセンス

| 対象 | ライセンス |
| --- | --- |
| ソースコード | [GPL-3.0](LICENSE)（ESP32Klipper と同じ） |
| `case/` の設計データ（CAD、STL/3MF、画像） | [CC BY-NC-SA 4.0](https://creativecommons.org/licenses/by-nc-sa/4.0/deed.ja)（[case/LICENSE](case/LICENSE)） |
