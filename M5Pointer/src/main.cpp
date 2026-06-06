#include <M5Unified.h>
#include <BleMouse.h>

// BLEデバイス名の設定
BleMouse bleMouse("M5-Pointer", "M5Stack");

// 制御パラメータのチューニング用
const float SENSITIVITY = 0.4f; // 感度ゲイン
const float DEADBAND = 2.0f;    // 不感帯 (dps)

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Imu.init();

    bleMouse.begin();
    M5.Display.setTextSize(2);
    M5.Display.println("BLE Ready");
}

void loop() {
    M5.update();

    if (bleMouse.isConnected()) {
        float gyroX, gyroY, gyroZ;
        M5.Imu.getGyroData(&gyroX, &gyroY, &gyroZ);

        // 不感帯処理と感度調整による移動量の算出
        float moveX = (abs(gyroZ) > DEADBAND) ? -gyroZ * SENSITIVITY : 0;
        float moveY = (abs(gyroX) > DEADBAND) ? -gyroX * SENSITIVITY : 0;

        // 【ポインター移動】
        // 側面ボタン(BtnB)を押している間だけポインターとして機能する（クラッチ）
        if (M5.BtnB.isPressed() && (moveX != 0 || moveY != 0)) {
            // BleMouse.moveは(X, Y, Wheel)の順
            bleMouse.move((signed char)moveX, (signed char)moveY);
        }

        // 【スライド操作】
        // 前面ボタン(BtnA)のクリックでスライドを進める（左クリック）
        if (M5.BtnA.wasPressed()) {
            bleMouse.click(MOUSE_LEFT);
        }
    }

    // 制御周期の確保（10ms = 100Hz）
    delay(10);
}