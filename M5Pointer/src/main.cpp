#include <M5Unified.h>
#include "USB.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h"

// USB HIDのインスタンス作成
USBHIDMouse Mouse;
USBHIDKeyboard Keyboard;

// チューニング用パラメータ
const float SENSITIVITY = 0.5f; // マウスの移動感度（大きくすると速く動く）
const float DEADBAND = 2.5f;    // 手ブレ防止の不感帯（dps単位。これ以下の微小な動きは無視）

void setup() {
    // M5Stackの初期化
    auto cfg = M5.config();
    M5.begin(cfg);
    
    // IMU（慣性計測装置）の初期化
    M5.Imu.init();

    // USB HIDの開始
    Mouse.begin();
    Keyboard.begin();
    USB.begin();

    // AtomS3の画面に状態を表示
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(GREEN);
    M5.Display.setTextDatum(middle_center);
    M5.Display.drawString("Wired", M5.Display.width() / 2, M5.Display.height() / 2 - 10);
    M5.Display.drawString("Ready", M5.Display.width() / 2, M5.Display.height() / 2 + 10);
}

void loop() {
    // ボタンやセンサーの状態を更新
    M5.update();

    // ジャイロセンサーから角速度を取得
    float gyroX, gyroY, gyroZ;
    M5.Imu.getGyroData(&gyroX, &gyroY, &gyroZ);

    // デッドゾーン判定と移動量の計算
    // 本体の持ち方や向きに合わせて、軸（gx, gy, gz）と符号（- / +）を調整してください
    int moveX = 0;
    int moveY = 0;

    if (abs(gyroZ) > DEADBAND) {
        moveX = (int)(-gyroZ * SENSITIVITY);
    }
    if (abs(gyroX) > DEADBAND) {
        moveY = (int)(-gyroX * SENSITIVITY);
    }

    // マウスカーソルを移動
    if (moveX != 0 || moveY != 0) {
        Mouse.move(moveX, moveY);
    }

    // 前面ボタン（液晶画面全体がボタンになっています）の処理
    if (M5.BtnA.wasClicked()) {
        // 短押し：次のスライドへ（右矢印キー）
        Keyboard.press(KEY_RIGHT_ARROW);
        delay(10);
        Keyboard.releaseAll();
        
        // 画面を一瞬白くしてフィードバック
        M5.Display.clear(WHITE);
        delay(50);
        M5.Display.clear(BLACK);
        M5.Display.drawString("NEXT", M5.Display.width() / 2, M5.Display.height() / 2);
    } 
    else if (M5.BtnA.wasHold()) {
        // 長押し：前のスライドへ（左矢印キー）
        Keyboard.press(KEY_LEFT_ARROW);
        delay(10);
        Keyboard.releaseAll();

        // 画面を一瞬赤くしてフィードバック
        M5.Display.clear(RED);
        delay(50);
        M5.Display.clear(BLACK);
        M5.Display.drawString("PREV", M5.Display.width() / 2, M5.Display.height() / 2);
    }

    // ループ周期の調整（約100Hz）
    delay(10);
}