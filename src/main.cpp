#include <Arduino.h>
#include <ESP32Servo.h>

// --- 腳位定義 ---
// 底盤馬達 (L298N IN1~IN4)
const int IN1 = 14;
const int IN2 = 27;
const int IN3 = 26;
const int IN4 = 25;

// 三個伺服馬達腳位
const int SERVO_PINS[] = {18, 19, 21}; 
Servo myServos[3];

TaskHandle_t ClawTaskHandle;

// --- Core 0 任務：管理三個伺服馬達 ---
void ClawTask(void * pvParameters) {
    // 初始化三個伺服馬達
    for(int i = 0; i < 3; i++) {
        myServos[i].setPeriodHertz(50);
        myServos[i].attach(SERVO_PINS[i], 500, 2400);
    }

    for(;;) {
        Serial.println("[Core 0] 夾爪序列動作：張開/下降");
        myServos[0].write(45);  // 馬達 1
        vTaskDelay(500 / portTICK_PERIOD_MS); // 錯開 0.5 秒減少瞬間電流
        myServos[1].write(120); // 馬達 2
        vTaskDelay(500 / portTICK_PERIOD_MS);
        myServos[2].write(0);   // 馬達 3
        vTaskDelay(3000 / portTICK_PERIOD_MS);

        Serial.println("[Core 0] 夾爪序列動作：夾緊/上升");
        myServos[0].write(135);
        vTaskDelay(500 / portTICK_PERIOD_MS);
        myServos[1].write(60);
        vTaskDelay(500 / portTICK_PERIOD_MS);
        myServos[2].write(90);
        vTaskDelay(3000 / portTICK_PERIOD_MS);
    }
}

void setup() {
    Serial.begin(115200);

    // 1. 初始化底盤腳位
    pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);

    // 2. 分配 PWM 資源 (建議分配足夠的 Timer)
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    // 3. 建立 Core 0 任務
    xTaskCreatePinnedToCore(
        ClawTask, "ClawTask", 4096, NULL, 1, &ClawTaskHandle, 0
    );

    Serial.println("系統就緒：雙核心全功能運作 (底盤 + 3伺服)");
}

void loop() {
    // Core 1：處理底盤差動邏輯
    // 示範：前進 3 秒 -> 停止 2 秒
    digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW);
    digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW);
    vTaskDelay(3000 / portTICK_PERIOD_MS);

    digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
    vTaskDelay(2000 / portTICK_PERIOD_MS);
}