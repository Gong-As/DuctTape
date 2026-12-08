#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h>
#include <WebServer.h>
#include "pic.h"    // 引入图片文件

// ================= 引脚定义 =================
#define OLED_SDA 4
#define OLED_SCL 5
Adafruit_SSD1306 display(128, 64, &Wire, -1);

#define STBY 10
#define AIN1 0
#define AIN2 1
#define PWMA 2
#define BIN1 3
#define BIN2 6
#define PWMB 7
#define BUZZER_PIN 20

// ================= WiFi 配置 =================
const char* ssid = "DuctTape";
const char* password = "12345678";
WebServer server(80);
int motorSpeed = 150;

// ================= 全局状态变量 =================
int currentOLEDMode = 0;
String currentOLEDText = "Ready";
unsigned long lastBlinkTime = 0;
bool isShowingHao = false; 
bool isAutoMode = false;
int autoStep = 0;
unsigned long autoTimer = 0;

// ================= 音乐相关 =================
// 音符频率定义
#define NOTE_C4  262
#define NOTE_D4  294
#define NOTE_E4  330
#define NOTE_F4  349
#define NOTE_G4  392
#define NOTE_A4  440
#define NOTE_B4  494
#define NOTE_C5  523
#define NOTE_D5  587
#define NOTE_E5  659
#define NOTE_F5  698
#define NOTE_G5  784
#define NOTE_A5  880
#define NOTE_B5  988

// 1. 超级马里奥
int mario_melody[] = {
  NOTE_E5, NOTE_E5, 0, NOTE_E5, 0, NOTE_C5, NOTE_E5, 0,
  NOTE_G5, 0, 0, 0, NOTE_G4, 0, 0, 0,
  NOTE_C5, 0, 0, NOTE_G4, 0, 0, NOTE_E4, 0, 0,
  NOTE_A4, 0, NOTE_B4, 0, NOTE_A4, NOTE_G4, NOTE_E5, NOTE_G5,
  NOTE_A5, NOTE_F5, NOTE_G5, 0, NOTE_E5, 0, NOTE_C5, NOTE_D5, NOTE_B4, 0
};
int mario_durations[] = {
  8, 8, 8, 8, 8, 8, 8, 8,
  8, 8, 4, 8, 8, 8, 4, 4,
  8, 8, 8, 8, 8, 8, 8, 8,
  4, 4, 4, 4, 4, 4, 8, 8,
  8, 8, 8, 8, 8, 8, 8, 8, 8, 4
};


// 2. TAKEDISKRUSH (副歌高潮部分)
int tak_melody[] = {
  // 第一行：33 2354 333 2562
  NOTE_E4, NOTE_E4, NOTE_D4, NOTE_E4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_G4, NOTE_A4, NOTE_D4,
  // 第二行：333 2354 3433 352
  NOTE_E4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_E4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_F4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_G4, NOTE_D4,
  // 第三行：33 2354 333 2562
  NOTE_E4, NOTE_E4, NOTE_D4, NOTE_E4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_G4, NOTE_A4, NOTE_D4,
  // 第四行：333 2354 3433
  NOTE_E4, NOTE_E4, NOTE_E4, NOTE_D4, NOTE_E4, NOTE_G4, NOTE_F4, NOTE_E4, NOTE_F4, NOTE_E4, NOTE_E4
};

int tak_durations[] = {
  // 第一行节奏
  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 4,
  // 第二行节奏
  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 4,
  // 第三行节奏
  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 4,
  // 第四行节奏
  8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 4
};

// ================= 电机函数 =================
void moveForward() { digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW); analogWrite(PWMA, motorSpeed); digitalWrite(BIN1, HIGH); digitalWrite(BIN2, LOW); analogWrite(PWMB, motorSpeed); }
void moveBackward() { digitalWrite(AIN1, LOW); digitalWrite(AIN2, HIGH); analogWrite(PWMA, motorSpeed); digitalWrite(BIN1, LOW); digitalWrite(BIN2, HIGH); analogWrite(PWMB, motorSpeed); }
void turnLeft() { digitalWrite(AIN1, LOW); digitalWrite(AIN2, HIGH); analogWrite(PWMA, motorSpeed); digitalWrite(BIN1, HIGH); digitalWrite(BIN2, LOW); analogWrite(PWMB, motorSpeed); }
void turnRight() { digitalWrite(AIN1, HIGH); digitalWrite(AIN2, LOW); analogWrite(PWMA, motorSpeed); digitalWrite(BIN1, LOW); digitalWrite(BIN2, HIGH); analogWrite(PWMB, motorSpeed); }
void stopMotor() { digitalWrite(AIN1, LOW); digitalWrite(AIN2, LOW); analogWrite(PWMA, 0); digitalWrite(BIN1, LOW); digitalWrite(BIN2, LOW); analogWrite(PWMB, 0); }

// ================= OLED 表情函数 =================
void drawCatBase() { display.drawRoundRect(34, 5, 60, 36, 8, WHITE); display.fillTriangle(38, 9, 42, -5, 50, 7, WHITE); display.fillTriangle(90, 9, 86, -5, 78, 7, WHITE); display.drawLine(24, 20, 34, 22, WHITE); display.drawLine(24, 25, 34, 26, WHITE); display.drawLine(104, 20, 94, 22, WHITE); display.drawLine(104, 25, 94, 26, WHITE); }
void drawCatNormal() { drawCatBase(); display.fillCircle(52, 18, 3, WHITE); display.fillCircle(76, 18, 3, WHITE); display.drawLine(60, 30, 64, 33, WHITE); display.drawLine(64, 33, 68, 30, WHITE); }
void drawCatHappy() { drawCatBase(); display.drawCircle(52, 20, 4, WHITE); display.fillRect(48, 20, 8, 5, BLACK); display.drawCircle(76, 20, 4, WHITE); display.fillRect(72, 20, 8, 5, BLACK); display.drawCircle(64, 30, 5, WHITE); display.fillRect(59, 30, 10, 5, BLACK); }
void drawCatSad() { drawCatBase(); display.fillRect(50, 14, 4, 12, WHITE); display.fillRect(74, 14, 4, 12, WHITE); display.drawLine(60, 33, 64, 29, WHITE); display.drawLine(64, 29, 68, 33, WHITE); }
void drawCatLeft() { drawCatBase(); display.drawCircle(52, 18, 4, WHITE); display.fillCircle(50, 18, 2, WHITE); display.drawCircle(76, 18, 4, WHITE); display.fillCircle(74, 18, 2, WHITE); display.drawLine(60, 30, 68, 30, WHITE); }
void drawCatRight() { drawCatBase(); display.drawCircle(52, 18, 4, WHITE); display.fillCircle(54, 18, 2, WHITE); display.drawCircle(76, 18, 4, WHITE); display.fillCircle(78, 18, 2, WHITE); display.drawLine(60, 30, 68, 30, WHITE); }

void updateOLED(int mode, String text) {
  isShowingHao = false;
  currentOLEDMode = mode;
  currentOLEDText = text;
  display.clearDisplay(); display.setTextSize(1); display.setTextColor(SSD1306_WHITE);
  if (mode == 0) drawCatNormal();
  else if (mode == 1) drawCatHappy();
  else if (mode == 2) drawCatSad();
  else if (mode == 3) drawCatLeft();
  else if (mode == 4) drawCatRight();
  display.setCursor(5, 52); display.print("Status: "); display.print(text); display.display();
}

// ================= 通用播放音乐函数 =================
void playSong(int* melody, int* durations, int length) {
  stopMotor();
  updateOLED(1, "Playing...");
  for (int thisNote = 0; thisNote < length; thisNote++) {
    int noteDuration = 1000 / durations[thisNote];
    if (melody[thisNote] == 0) {
      noTone(BUZZER_PIN); delay(noteDuration);
    } else {
      tone(BUZZER_PIN, melody[thisNote], noteDuration);
      delay(noteDuration * 1.15); 
      noTone(BUZZER_PIN);
    }
  }
  updateOLED(0, "Stop");
}

// 播放马里奥
void playMario() { playSong(mario_melody, mario_durations, sizeof(mario_melody) / sizeof(mario_melody[0])); }
// 播放 TAKEDISKRUSH
void playTak() { playSong(tak_melody, tak_durations, sizeof(tak_melody) / sizeof(tak_melody[0])); }

// ================= 显示“豪”图片 =================
void showHaoImage() {
  isShowingHao = true; 
  display.clearDisplay();
  display.drawBitmap(0, 0, epd_bitmap_hao_pic, 128, 64, WHITE);
  display.display();
}

// ================= 网页代码 =================
const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
  <meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no"><title>DuctTape Car</title>
  <style>
    body { background-color: #1a1a2e; color: #fff; font-family: Arial, sans-serif; text-align: center; margin: 0; padding: 20px; user-select: none; -webkit-user-select: none; }
    h1 { color: #e94560; margin-bottom: 20px; font-size: 24px; }
    .pad { display: grid; grid-template-columns: repeat(3, 1fr); gap: 10px; max-width: 300px; margin: 0 auto; }
    .btn { background-color: #16213e; border: 2px solid #0f3460; color: #fff; font-size: 24px; padding: 20px 0; border-radius: 15px; box-shadow: 0 4px 6px rgba(0,0,0,0.3); transition: all 0.1s; touch-action: none; }
    .btn:active { background-color: #e94560; transform: scale(0.95); }
    .btn.empty { visibility: hidden; }
    .section-title { color: #e94560; margin-top: 25px; margin-bottom: 10px; font-size: 16px; font-weight: bold; }
    .btn-small { display: inline-block; background-color: #16213e; border: 2px solid #0f3460; color: #fff; font-size: 14px; padding: 10px 15px; margin: 5px; border-radius: 8px; }
    .btn-small:active { background-color: #e94560; }
    .btn-hao { background-color: #e94560; border-color: #e94560; font-weight: bold; font-size: 20px; padding: 15px 30px; border-radius: 12px; color: #fff; margin-top: 10px; display: inline-block; }
  </style>
</head>
<body>
  <h1>DuctTape Car</h1>
  <div class="pad">
    <div class="btn empty"></div><div class="btn" ontouchstart="send('F')" onmousedown="send('F')" ontouchend="send('S')" onmouseup="send('S')">⬆️</div><div class="btn empty"></div>
    <div class="btn" ontouchstart="send('L')" onmousedown="send('L')" ontouchend="send('S')" onmouseup="send('S')">⬅️</div><div class="btn" ontouchstart="send('S')" onmousedown="send('S')">⏹️</div><div class="btn" ontouchstart="send('R')" onmousedown="send('R')" ontouchend="send('S')" onmouseup="send('S')">➡️</div>
    <div class="btn empty"></div><div class="btn" ontouchstart="send('B')" onmousedown="send('B')" ontouchend="send('S')" onmouseup="send('S')">⬇️</div><div class="btn empty"></div>
  </div>
  
  <div class="section-title">🎵 音乐 & 特技</div>
  <div>
    <div class="btn-small" ontouchstart="send('M1')" onmousedown="send('M1')">🎮 超级马里奥</div>
    <div class="btn-small" ontouchstart="send('M2')" onmousedown="send('M2')">🎵 TAKEDISKRUSH</div>
    <div class="btn-small" ontouchstart="send('T1')" onmousedown="send('T1')">🎬 自动走正方形</div>
  </div>
  
  <div class="section-title">⚡ 速度切换</div>
  <div><div class="btn-small" ontouchstart="send('S1')" onmousedown="send('S1')">🐢 慢速</div><div class="btn-small" ontouchstart="send('S2')" onmousedown="send('S2')">🚶 中速</div><div class="btn-small" ontouchstart="send('S3')" onmousedown="send('S3')">🚀 高速</div></div>
  
  <div class="section-title">😺 表情切换</div>
  <div>
    <div class="btn-small" ontouchstart="send('E0')" onmousedown="send('E0')">😶 正常</div><div class="btn-small" ontouchstart="send('E1')" onmousedown="send('E1')">😻 开心</div><div class="btn-small" ontouchstart="send('E2')" onmousedown="send('E2')">😿 委屈</div><div class="btn-small" ontouchstart="send('E3')" onmousedown="send('E3')">👀 左看</div><div class="btn-small" ontouchstart="send('E4')" onmousedown="send('E4')">👀 右看</div>
  </div>
  
  <div class="section-title">🎨 图片</div>
  <div><div class="btn-hao" ontouchstart="send('H')" onmousedown="send('H')">豪</div></div>
  <script> function send(cmd) { fetch('/cmd?action=' + cmd); } </script>
</body>
</html>
)rawliteral";

// ================= Web 服务器处理 =================
void handleRoot() { server.send(200, "text/html", index_html); }
void handleCmd() {
  String action = server.arg("action");
  if (action != "T1") { isAutoMode = false; autoStep = 0; }
  
  if (action == "F") { moveForward(); updateOLED(1, "Forward"); }
  else if (action == "B") { moveBackward(); updateOLED(2, "Backward"); }
  else if (action == "L") { turnLeft(); updateOLED(3, "Left"); }
  else if (action == "R") { turnRight(); updateOLED(4, "Right"); }
  else if (action == "S") { stopMotor(); updateOLED(0, "Stop"); }
  else if (action == "S1") { motorSpeed = 80;  updateOLED(0, "Slow"); }
  else if (action == "S2") { motorSpeed = 150; updateOLED(0, "Mid"); }
  else if (action == "S3") { motorSpeed = 255; updateOLED(0, "Fast"); }
  else if (action == "E0") { updateOLED(0, "Normal"); }
  else if (action == "E1") { updateOLED(1, "Happy"); }
  else if (action == "E2") { updateOLED(2, "Sad"); }
  else if (action == "E3") { updateOLED(3, "Look Left"); }
  else if (action == "E4") { updateOLED(4, "Look Right"); }
  
  else if (action == "M1") { playMario(); }    // 播放马里奥
  else if (action == "M2") { playTak(); }      // 播放 TAKEDISKRUSH
  
  else if (action == "T1") { isAutoMode = true; autoStep = 1; autoTimer = millis(); moveForward(); updateOLED(1, "Auto: Square"); }
  else if (action == "H") { showHaoImage(); }
  
  server.send(200, "text/plain", "OK");
}

// ================= Setup =================
void setup() {
  Serial.begin(115200);
  delay(3000);
  pinMode(STBY, OUTPUT); digitalWrite(STBY, HIGH);
  pinMode(AIN1, OUTPUT); pinMode(AIN2, OUTPUT); pinMode(PWMA, OUTPUT);
  pinMode(BIN1, OUTPUT); pinMode(BIN2, OUTPUT); pinMode(PWMB, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  stopMotor();
  Wire.begin(OLED_SDA, OLED_SCL);
  if (display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) { updateOLED(0, "WiFi Ready"); }
  WiFi.softAP(ssid, password);
  WiFi.setTxPower(WIFI_POWER_8_5dBm);
  Serial.print("WiFi IP: "); Serial.println(WiFi.softAPIP());
  server.on("/", handleRoot);
  server.on("/cmd", handleCmd);
  server.begin();
}

// ================= Loop =================
void loop() {
  server.handleClient();
  unsigned long currentMillis = millis();

  // 自动眨眼动画
  if (currentMillis - lastBlinkTime > 3000 && !isShowingHao) {
    lastBlinkTime = currentMillis;
    display.fillRect(48, 14, 8, 10, BLACK);
    display.fillRect(72, 14, 8, 10, BLACK);
    display.display();
    delay(150);
    updateOLED(currentOLEDMode, currentOLEDText);
  }

  // 自动走正方形状态机
  if (isAutoMode) {
    if (autoStep == 1) { if (currentMillis - autoTimer > 2000) { turnRight(); updateOLED(4, "Auto: Turn"); autoStep = 2; autoTimer = currentMillis; } }
    else if (autoStep == 2) { if (currentMillis - autoTimer > 1000) { moveForward(); updateOLED(1, "Auto: Forward"); autoStep = 3; autoTimer = currentMillis; } }
    else if (autoStep == 3) { if (currentMillis - autoTimer > 2000) { turnRight(); updateOLED(4, "Auto: Turn"); autoStep = 4; autoTimer = currentMillis; } }
    else if (autoStep == 4) { if (currentMillis - autoTimer > 1000) { moveForward(); updateOLED(1, "Auto: Forward"); autoStep = 5; autoTimer = currentMillis; } }
    else if (autoStep == 5) { if (currentMillis - autoTimer > 2000) { turnRight(); updateOLED(4, "Auto: Turn"); autoStep = 6; autoTimer = currentMillis; } }
    else if (autoStep == 6) { if (currentMillis - autoTimer > 1000) { moveForward(); updateOLED(1, "Auto: Forward"); autoStep = 7; autoTimer = currentMillis; } }
    else if (autoStep == 7) { if (currentMillis - autoTimer > 2000) { turnRight(); updateOLED(4, "Auto: Turn"); autoStep = 8; autoTimer = currentMillis; } }
    else if (autoStep == 8) { if (currentMillis - autoTimer > 1000) { stopMotor(); updateOLED(0, "Auto: Done"); isAutoMode = false; autoStep = 0; } }
  }
}
