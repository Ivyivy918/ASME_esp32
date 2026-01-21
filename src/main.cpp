#include <Arduino.h>
#include <ESP32Servo.h>

// --- 腳位定義 ---
// 底盤馬達
const int IN1 = 14, IN2 = 27; // 左輪
const int IN3 = 26, IN4 = 25; // 右輪
const int ENA = 32, ENB = 33; // 速度控制 (PWM)

// 伺服馬達
const int SERVO_PINS[] = {18, 19, 21}; 
Servo myServos[3];

// --- 全域變數 ---
const int FAST = 255; 
const int SLOW = 140; // 如果轉向不明顯，可以微調這個數值
int servoAngles[] = {90, 90, 90}; 
const int stepAngle = 10; // 伺服馬達每次移動的角度

// --- Core 0 任務：管理三個伺服馬達 ---
void ClawTask(void * pvParameters) {
    for(int i = 0; i < 3; i++) {
        myServos[i].setPeriodHertz(50);
        myServos[i].attach(SERVO_PINS[i], 500, 2400);
        myServos[i].write(servoAngles[i]);
    }

    for(;;) {
        // 持續更新角度
        for(int i = 0; i < 3; i++) {
            myServos[i].write(servoAngles[i]);
        }
        vTaskDelay(20 / portTICK_PERIOD_MS); 
    }
}

// 底盤驅動函式 (執行 0.15 秒後停止)
void drive(int s1, int s2, int s3, int s4, int speedL, int speedR) {
    analogWrite(ENA, speedL);
    analogWrite(ENB, speedR);
    digitalWrite(IN1, s1); digitalWrite(IN2, s2);
    digitalWrite(IN3, s3); digitalWrite(IN4, s4);
    
    delay(150); 
    
    digitalWrite(IN1, LOW); digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW); digitalWrite(IN4, LOW);
    analogWrite(ENA, 0);   analogWrite(ENB, 0);
}

void setup() {
    Serial.begin(115200);

    // 1. 初始化底盤
    pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT);
    pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT);
    pinMode(ENA, OUTPUT); pinMode(ENB, OUTPUT);

    // 2. 分配 PWM 資源
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    ESP32PWM::allocateTimer(2);
    ESP32PWM::allocateTimer(3);

    // 3. 建立 Core 0 任務處理伺服
    xTaskCreatePinnedToCore(
        ClawTask, "ClawTask", 4096, NULL, 1, NULL, 0
    );

    Serial.println("系統就緒！控制說明：");
    Serial.println("底盤：w, s, a, d");
    Serial.println("伺服1(18)：u / j");
    Serial.println("伺服2(19)：i / k");
    Serial.println("伺服3(21)：o / l");
}

void loop() {
    // Core 1：處理鍵盤指令
    if (Serial.available() > 0) {
        char cmd = Serial.read();
        
        // --- 底盤控制 ---
        if (cmd == 'w') drive(HIGH, LOW, HIGH, LOW, FAST, FAST);
        else if (cmd == 's') drive(LOW, HIGH, LOW, HIGH, FAST, FAST);
        else if (cmd == 'a') drive(HIGH, LOW, HIGH, LOW, SLOW, FAST); // 左轉 (左慢右快)
        else if (cmd == 'd') drive(HIGH, LOW, HIGH, LOW, FAST, SLOW); // 右轉 (左快右慢)

        // --- 伺服控制 (點擊式增加/減少角度) ---
        else if (cmd == 'u') servoAngles[0] = min(180, servoAngles[0] + stepAngle);
        else if (cmd == 'j') servoAngles[0] = max(0, servoAngles[0] - stepAngle);
        
        else if (cmd == 'i') servoAngles[1] = min(180, servoAngles[1] + stepAngle);
        else if (cmd == 'k') servoAngles[1] = max(0, servoAngles[1] - stepAngle);
        
        else if (cmd == 'o') servoAngles[2] = min(180, servoAngles[2] + stepAngle);
        else if (cmd == 'l') servoAngles[2] = max(0, servoAngles[2] - stepAngle);
    }
}