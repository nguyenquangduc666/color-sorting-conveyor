#include <WiFi.h>
#include <WebServer.h>
#include <ESP32Servo.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

LiquidCrystal_I2C lcd(0x27, 16, 2);

const char* WIFI_SSID = "LEGION";
const char* WIFI_PASS = "conmeobeo";

#define SERVO1_PIN   13
#define SERVO2_PIN   14
#define SERVO3_PIN   12
#define BTN_RUN      25
#define MOTOR_PIN    32

Servo servo1;
Servo servo2;
Servo servo3;
WebServer server(80);

bool systemRunning = false;

// ── Ham dieu khien motor ──────────────────────────────────────
void motorStart() {
  digitalWrite(MOTOR_PIN, HIGH);
  Serial.println("[MOTOR] CHAY");
}

void motorStop() {
  digitalWrite(MOTOR_PIN, LOW);
  Serial.println("[MOTOR] DUNG");
}

// ── LCD ───────────────────────────────────────────────────────
void lcdShow(String line1, String line2) {
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print(line1);
  lcd.setCursor(0, 1); lcd.print(line2);
}

// ── D13: cho 4s -> 0deg -> giu 15s -> 65deg ──────────────────
enum S1State { S1_IDLE, S1_DELAY, S1_OUT, S1_BACK };
S1State       s1     = S1_IDLE;
unsigned long s1Ms   = 0;
bool          s1Busy = false;

void triggerS1() {
  if (s1Busy || !systemRunning) return;
  s1Busy = true; s1 = S1_DELAY; s1Ms = millis();
  Serial.println("[D13] nhan lenh -> cho 4s...");
}

void updateS1() {
  if (s1 == S1_IDLE) return;
  unsigned long now = millis();
  if (s1 == S1_DELAY && now - s1Ms >= 4000) {
    servo1.write(0); s1 = S1_OUT; s1Ms = now;
    Serial.println("[D13] di chuyen -> giu 15s");
  }
  if (s1 == S1_OUT && now - s1Ms >= 15000) {
    servo1.write(65); s1 = S1_BACK; s1Ms = now;
    Serial.println("[D13] tro ve 65deg");
  }
  if (s1 == S1_BACK && now - s1Ms >= 1000) {
    s1 = S1_IDLE; s1Busy = false;
    Serial.println("[D13] idle - san sang");
  }
}

// ── D14: cho 0.5s -> 0deg -> giu 9s -> 65deg ─────────────────
enum S2State { S2_IDLE, S2_DELAY, S2_OUT, S2_BACK };
S2State       s2     = S2_IDLE;
unsigned long s2Ms   = 0;
bool          s2Busy = false;

void triggerS2() {
  if (s2Busy || !systemRunning) return;
  s2Busy = true; s2 = S2_DELAY; s2Ms = millis();
  Serial.println("[D14] nhan lenh -> cho 0.5s...");
}

void updateS2() {
  if (s2 == S2_IDLE) return;
  unsigned long now = millis();
  if (s2 == S2_DELAY && now - s2Ms >= 500) {
    servo2.write(0); s2 = S2_OUT; s2Ms = now;
    Serial.println("[D14] di chuyen -> giu 9s");
  }
  if (s2 == S2_OUT && now - s2Ms >= 11000) {
    servo2.write(65); s2 = S2_BACK; s2Ms = now;
    Serial.println("[D14] tro ve 65deg");
  }
  if (s2 == S2_BACK && now - s2Ms >= 500) {
    s2 = S2_IDLE; s2Busy = false;
    Serial.println("[D14] idle - san sang");
  }
}

// ── D12: tu dong lap lai moi 17 giay ─────────────────────────
enum S3State { S3_WAIT, S3_OUT, S3_BACK };
S3State       s3   = S3_WAIT;
unsigned long s3Ms = 0;

void updateS3() {
  if (!systemRunning) return;
  unsigned long now = millis();
  if (s3 == S3_WAIT && now - s3Ms >= 18000) {
    servo3.write(0); s3 = S3_OUT; s3Ms = now;
    Serial.println("[D12] GO 90->0");
  }
  if (s3 == S3_OUT && now - s3Ms >= 1000) {
    servo3.write(90); s3 = S3_BACK; s3Ms = now;
  }
  if (s3 == S3_BACK && now - s3Ms >= 1000) {
    s3 = S3_WAIT; s3Ms = now;
    Serial.println("[D12] HOME - next in 17s");
  }
}

// ── Xu ly nut nhan ────────────────────────────────────────────
// Thuong mo + INPUT_PULLUP:
// Tha ra -> HIGH -> DUNG
// Nhan   -> LOW  -> CHAY
void handleButtons() {
  bool btnPressed = (digitalRead(BTN_RUN) == LOW);

  if (btnPressed && !systemRunning) {
    systemRunning = true;
    servo3.write(0);
    s3 = S3_OUT;
    s3Ms = millis();
    motorStart();
    lcdShow("NHAN DIEN:      ", "                ");
    Serial.println("[BTN] NHAN -> he thong CHAY");
  }

  if (!btnPressed && systemRunning) {
    systemRunning = false;
    motorStop();
    servo1.write(65); s1 = S1_IDLE; s1Busy = false;
    servo2.write(65); s2 = S2_IDLE; s2Busy = false;
    servo3.write(90); s3 = S3_WAIT;
    lcdShow("HE THONG        ", "DA DUNG         ");
    Serial.println("[BTN] THA -> he thong DUNG");
  }
}

// ── HTTP Handlers ─────────────────────────────────────────────
void handleRed() {
  server.send(200, "text/plain", "RED OK");
  if (!systemRunning) return;
  lcdShow("NHAN DIEN:      ", "MAU DO          ");
  triggerS1();
  Serial.println("[CMD] RED received");
}

void handleBlue() {
  server.send(200, "text/plain", "BLUE OK");
  if (!systemRunning) return;
  lcdShow("NHAN DIEN:      ", "MAU XANH DUONG  ");
  triggerS2();
  Serial.println("[CMD] BLUE received");
}

void handleWhite() {
  server.send(200, "text/plain", "WHITE OK");
  if (!systemRunning) return;
  lcdShow("NHAN DIEN:      ", "MAU TRANG       ");
  Serial.println("[CMD] WHITE - no servo");
}

void handleOff() {
  server.send(200, "text/plain", "OFF OK");
  if (!s1Busy) servo1.write(65);
  if (!s2Busy) servo2.write(65);
  if (!s1Busy && !s2Busy && systemRunning)
    lcdShow("NHAN DIEN:      ", "                ");
  Serial.println("[CMD] OFF");
}

void handleNotFound() {
  server.send(404, "text/plain", "Not found");
}

// ── Setup ─────────────────────────────────────────────────────
void setup() {
  Serial.begin(115200);
  Serial.println("\n=== PHAN LOAI SAN PHAM THEO MAU ===");

  pinMode(BTN_RUN,   INPUT_PULLUP);
  pinMode(MOTOR_PIN, OUTPUT);
  motorStop();

  // LCD - loi chao 5 giay
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0); lcd.print("Cam on thay giao");
  lcd.setCursor(0, 1); lcd.print("huong dan:      ");
  delay(2500);
  lcd.clear();
  lcd.setCursor(0, 0); lcd.print("LE VAN QUANG    ");
  delay(2500);
  lcdShow("GIU NUT DE CHAY ", "                ");

  // Servo ve home
  servo1.attach(SERVO1_PIN); servo1.write(65);
  servo2.attach(SERVO2_PIN); servo2.write(65);
  servo3.attach(SERVO3_PIN); servo3.write(90);
  Serial.println("Servo home: D13=65 D14=65 D12=90");

  // Ket noi WiFi
  WiFi.mode(WIFI_STA);
  WiFi.disconnect(true);
  delay(200);
  Serial.printf("Connecting [%s]", WIFI_SSID);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long t = millis();
  while (WiFi.status() != WL_CONNECTED) {
    delay(500); Serial.print(".");
    if ((millis() - t) % 5000 < 500)
      Serial.printf(" [%d]", WiFi.status());
    if (millis() - t > 20000) {
      Serial.println("\n[WARN] timeout, thu lai...");
      WiFi.disconnect(true); delay(500);
      WiFi.begin(WIFI_SSID, WIFI_PASS); t = millis();
    }
  }
  Serial.printf("\nIP: %s\n", WiFi.localIP().toString().c_str());
  Serial.println("------------------------------------");

  server.on("/led/red",   handleRed);
  server.on("/led/blue",  handleBlue);
  server.on("/led/white", handleWhite);
  server.on("/led/off",   handleOff);
  server.onNotFound(handleNotFound);
  server.begin();

  Serial.println("Server san sang\n");
}

// ── Loop ──────────────────────────────────────────────────────
void loop() {
  handleButtons();
  server.handleClient();
  updateS1();
  updateS2();
  updateS3();
}