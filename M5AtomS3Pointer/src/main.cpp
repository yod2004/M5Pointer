#include <M5Unified.h>
#include "USB.h"
#include "USBHIDMouse.h"
#include "USBHIDKeyboard.h"

USBHIDMouse Mouse;
USBHIDKeyboard Keyboard;

// キャリブレーション用のオフセット変数
float gyroX_offset = 0.0f;
float gyroY_offset = 0.0f;
float gyroZ_offset = 0.0f;

// フィルタ・制御用パラメータ
const float SENSITIVITY = 0.6f;  // マウス感度
const float DEADBAND = 1.0f;     // 不感帯（キャリブレーションにより小さく設定可能）
const float EMA_ALPHA = 0.4f;    // EMAローパスフィルタの係数 (0.0〜1.0、小さいほど滑らか/遅延大)

// フィルタリング後の値（前回の値）
float filtered_gyroX = 0.0f;
float filtered_gyroZ = 0.0f;

// --- ジャイロのゼロ点補正関数 ---
void calibrateGyro() {
    M5.Display.clear(BLACK);
    M5.Display.setTextSize(2);
    M5.Display.setTextColor(YELLOW);
    M5.Display.drawString("Keep", M5.Display.width() / 2, M5.Display.height() / 2 - 10);
    M5.Display.drawString("Still...", M5.Display.width() / 2, M5.Display.height() / 2 + 10);

    const int samples = 500;
    float sumX = 0, sumY = 0, sumZ = 0;
    
    // 500回分のノイズをサンプリング
    for (int i = 0; i < samples; i++) {
        M5.update();
        float gx, gy, gz;
        M5.Imu.getGyroData(&gx, &gy, &gz);
        sumX += gx;
        sumY += gy;
        sumZ += gz;
        delay(4); // 4ms * 500 = 約2秒間
    }
    
    // 平均値をオフセットとして記録
    gyroX_offset = sumX / samples;
    gyroY_offset = sumY / samples;
    gyroZ_offset = sumZ / samples;

    M5.Display.clear(BLACK);
    M5.Display.setTextColor(GREEN);
    M5.Display.drawString("Calibrated", M5.Display.width() / 2, M5.Display.height() / 2);
    delay(1000);
}

void setup() {
    auto cfg = M5.config();
    M5.begin(cfg);
    M5.Imu.init();
    M5.Display.setTextDatum(middle_center);

    Mouse.begin();
    Keyboard.begin();
    USB.begin();

    // 起動時にキャリブレーションを実行（机に置いたまま起動してください）
    calibrateGyro();

    M5.Display.clear(BLACK);
    M5.Display.drawString("Ready", M5.Display.width() / 2, M5.Display.height() / 2);
}

void loop() {
    M5.update();

    float gx, gy, gz;
    M5.Imu.getGyroData(&gx, &gy, &gz);

    // 1. キャリブレーション値（誤差）を引き算してドリフトを消去
    gx -= gyroX_offset;
    gy -= gyroY_offset;
    gz -= gyroZ_offset;

    // 2. EMA（指数移動平均）フィルタで手の震えを滑らかにする
    filtered_gyroX = (EMA_ALPHA * gx) + ((1.0f - EMA_ALPHA) * filtered_gyroX);
    filtered_gyroZ = (EMA_ALPHA * gz) + ((1.0f - EMA_ALPHA) * filtered_gyroZ);

    int moveX = 0;
    int moveY = 0;

    // 3. 微小なノイズをカット（デッドゾーン判定）
    if (abs(filtered_gyroZ) > DEADBAND) {
        moveX = (int)(-filtered_gyroZ * SENSITIVITY);
    }
    if (abs(filtered_gyroX) > DEADBAND) {
        moveY = (int)(-filtered_gyroX * SENSITIVITY);
    }

    if(M5.BtnA.wasPressed()){
        // Keyboard.press('A');
        // Keyboard.press(KEY_LEFT_CTRL);
        Keyboard.press(KEY_LEFT_CTRL);
        Keyboard.press(KEY_F15);
        Mouse.press(MOUSE_LEFT);
    }
    if(M5.BtnA.isPressed()){
        if (moveX != 0 || moveY != 0) {
            Mouse.move(moveX, moveY);
        }
    }
    if(M5.BtnA.wasReleased()){
        Mouse.release(MOUSE_LEFT);
        delay(50);
        Keyboard.releaseAll();
    }

    delay(10);
}