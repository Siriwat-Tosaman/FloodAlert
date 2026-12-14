// FloodAlert - ฉบับฝึกบน Wokwi (ไม่มี Wi-Fi) ใช้เฉพาะเซนเซอร์ ไฟ และบัซเซอร์
// ตรรกะเหมือนเฟิร์มแวร์จริง: ระดับน้ำ = H - ระยะที่วัดได้

const int PIN_TRIG = 5, PIN_ECHO = 18;
const int PIN_LED_G = 25, PIN_LED_Y = 26, PIN_LED_R = 27, PIN_BUZZER = 14;

// ค่าตั้ง (ซม.) ลองแก้แล้วดูผลได้
const float H = 60.0;   // ความสูงจากพื้นถึงเซนเซอร์
const float W = 10.0;   // ระดับเฝ้าระวัง
const float D = 20.0;   // ระดับอันตราย
const int FAULT_LIMIT = 3;          // อ่านไม่ได้ติดต่อกันกี่ครั้งจึงถือว่าเซนเซอร์ผิดปกติ
const unsigned long READ_INTERVAL_MS = 500;

enum Status { S_OK, S_WARN, S_DANGER, S_ERROR };

float waterLevel = 0;
bool sensorFault = false;
int failCount = 0;
int tickCount = 0;
bool beepState = false;
unsigned long lastRead = 0;

float readDistanceCm() {
  float v[5]; int n = 0;
  for (int i = 0; i < 5; i++) {
    digitalWrite(PIN_TRIG, LOW);  delayMicroseconds(2);
    digitalWrite(PIN_TRIG, HIGH); delayMicroseconds(10);
    digitalWrite(PIN_TRIG, LOW);
    long t = pulseIn(PIN_ECHO, HIGH, 30000);
    if (t > 0) v[n++] = t * 0.0343f / 2;
    delay(50);
  }
  if (n < 3) return -1;                       // อ่านได้น้อยกว่า 3 จาก 5 ครั้ง ถือว่าอ่านไม่ได้
  for (int i = 1; i < n; i++) {               // เรียงแล้วใช้ค่ากลาง (median)
    float key = v[i]; int j = i - 1;
    while (j >= 0 && v[j] > key) { v[j + 1] = v[j]; j--; }
    v[j + 1] = key;
  }
  return v[n / 2];
}

Status statusOf(float level) {
  if (level >= D) return S_DANGER;
  if (level >= W) return S_WARN;
  return S_OK;
}

void alarmUpdate(Status s) {
  tickCount++;
  if (s == S_ERROR) {                         // เซนเซอร์ผิดปกติ: ไฟกะพริบทั้งสามดวง + บี๊บสั้นๆ ทุก ~4 วินาที
    bool on = tickCount % 2;
    digitalWrite(PIN_LED_G, on); digitalWrite(PIN_LED_Y, on); digitalWrite(PIN_LED_R, on);
    digitalWrite(PIN_BUZZER, tickCount % 8 == 0);
    return;
  }
  digitalWrite(PIN_LED_G, s == S_OK);
  digitalWrite(PIN_LED_Y, s == S_WARN);
  digitalWrite(PIN_LED_R, s == S_DANGER);
  if (s == S_DANGER) digitalWrite(PIN_BUZZER, HIGH);          // ดังต่อเนื่อง
  else if (s == S_WARN) { beepState = !beepState; digitalWrite(PIN_BUZZER, beepState); }  // ดังเป็นจังหวะ
  else digitalWrite(PIN_BUZZER, LOW);
}

void setup() {
  Serial.begin(115200);
  pinMode(PIN_TRIG, OUTPUT); pinMode(PIN_ECHO, INPUT);
  pinMode(PIN_LED_G, OUTPUT); pinMode(PIN_LED_Y, OUTPUT);
  pinMode(PIN_LED_R, OUTPUT); pinMode(PIN_BUZZER, OUTPUT);
  Serial.println("FloodAlert (Wokwi) พร้อมแล้ว คลิกที่ HC-SR04 แล้วเลื่อนแถบเพื่อเปลี่ยนระยะ");
}

void loop() {
  if (millis() - lastRead >= READ_INTERVAL_MS) {
    lastRead = millis();
    float d = readDistanceCm();
    if (d > 0) {
      waterLevel = max(0.0f, H - d);
      failCount = 0; sensorFault = false;
    } else if (++failCount >= FAULT_LIMIT) {
      sensorFault = true;
    }
    Status s = sensorFault ? S_ERROR : statusOf(waterLevel);
    alarmUpdate(s);
    const char* names[] = { "ปกติ", "เฝ้าระวัง", "อันตราย", "เซนเซอร์ผิดปกติ" };
    Serial.printf("ระยะ=%.1f cm  ระดับน้ำ=%.1f cm  สถานะ=%s\n", d, waterLevel, names[s]);
  }
}
