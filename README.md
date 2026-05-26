# M5StickC Plus エアコンリモコン

M5StickC Plus を使って、スマホのブラウザからパナソニックエアコンをWiFi経由で操作する赤外線リモコンです。

## 対応機種
- エアコン：パナソニック CS-284DFL（kPanasonicDke モデル）

## 機能
- 冷房 / 暖房 / 除湿 の切り替え
- 温度設定（16〜30℃、0.5℃刻み）
- 風力設定（自動 / 最弱 / 弱 / 中 / 強 / 最強）
- 風向設定（自動 / 上 / 中上 / 中 / 中下 / 下）
- 前回の温度設定を再起動後も保持（Preferences）

## 必要なもの
- M5StickC Plus
- Arduino IDE 2.x
- M5Stack ESP32 ボードサポート
- IRremoteESP8266 ライブラリ

## 使い方
1. `m5stick-ac-remote.ino` を Arduino IDE で開く
2. SSIDとパスワードを自分のWiFiに書き換える
3. M5StickC Plus に書き込む
4. シリアルモニターに表示されるIPアドレスをスマホで開く
5. スマホのホーム画面に追加するとアプリっぽく使えます

## 配線
赤外線LEDは M5StickC Plus の内蔵IR送信（GPIO9）を使用。外付け不要。

## ライセンス
MIT