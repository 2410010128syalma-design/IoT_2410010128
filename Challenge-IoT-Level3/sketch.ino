#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>
#include <ESP32Servo.h>

#define NIM "2410010128"

// ====== WiFi & Broker ======
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_SERVER = "broker.emqx.io";
const int   MQTT_PORT = 1883;

// ====== Pin ======
#define DHT_PIN    15
#define DHT_TYPE   DHT22
#define LED_PIN    2
#define BUZZER_PIN 4
#define SERVO_PIN  13

// ====== PWM (LEDC) ======
// Channel dipilih berbeda dari channel yang dipakai ESP32Servo (core 2.x)
#define LED_FREQ     5000
#define LED_RES      8
#define LED_CH       4
// BUZZER_PWM 1 = bunyi (gelombang 1 kHz, lebih berat untuk simulasi)
// BUZZER_PWM 0 = ringan (hanya HIGH/LOW, simulasi lebih cepat, tanpa nada)
#define BUZZER_PWM   1
#define BUZZER_FREQ  1000
#define BUZZER_RES   8
#define BUZZER_CH    6

// ====== Ambang suhu ======
#define SUHU_BATAS 35.0
#define SERVO_VENT 90   // sudut ventilasi saat suhu tinggi (AUTO)
#define SERVO_OFF  0

// ====== Topik ======
const String T_SUHU       = String("iot/") + NIM + "/sensor/suhu";
const String T_LED_CMD    = String("iot/") + NIM + "/aktuator/led";
const String T_LED_STATUS = String("iot/") + NIM + "/status/led";
const String T_PWM        = String("iot/") + NIM + "/aktuator/pwm";
const String T_ALARM      = String("iot/") + NIM + "/alarm/suhu";
const String T_MODE       = String("iot/") + NIM + "/mode";
const String T_BUZZER     = String("iot/") + NIM + "/aktuator/buzzer";
const String T_SERVO      = String("iot/") + NIM + "/aktuator/servo";
const String T_MODE_ST    = String("iot/") + NIM + "/status/mode";
const String T_BUZZER_ST  = String("iot/") + NIM + "/status/buzzer";
const String T_SERVO_ST   = String("iot/") + NIM + "/status/servo";

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient client(espClient);
Servo servo;

unsigned long lastPublish = 0;
const unsigned long INTERVAL = 5000;  // 5 detik

int   pwmValue = 255;
bool  alarmActive = false;
bool  modeAuto = false;      // default: MANUAL
bool  buzzerOn = false;
int   servoAngle = 0;
float lastTemp = NAN;
bool  ledOn = false;

// ---------- LED PWM ----------
void setBrightness(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(LED_CH, duty);
#endif
}

// ---------- Buzzer (gelombang kotak 1 kHz lewat LEDC) ----------
void writeBuzzer(bool on) {
#if BUZZER_PWM
  int duty = on ? 128 : 0;
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(BUZZER_PIN, duty);
#else
  ledcWrite(BUZZER_CH, duty);
#endif
#else
  digitalWrite(BUZZER_PIN, on ? HIGH : LOW);
#endif
}

// ---------- Publish status ----------
void publishLedStatus(bool on) {
  ledOn = on;
  client.publish(T_LED_STATUS.c_str(), on ? "ON" : "OFF", true);
  Serial.printf("[PUB] %s -> %s\n", T_LED_STATUS.c_str(), on ? "ON" : "OFF");
}

void publishMode() {
  const char* m = modeAuto ? "AUTO" : "MANUAL";
  client.publish(T_MODE_ST.c_str(), m, true);
  Serial.printf("[PUB] %s -> %s\n", T_MODE_ST.c_str(), m);
}

void publishBuzzer() {
  client.publish(T_BUZZER_ST.c_str(), buzzerOn ? "ON" : "OFF", true);
  Serial.printf("[PUB] %s -> %s\n", T_BUZZER_ST.c_str(), buzzerOn ? "ON" : "OFF");
}

void publishServo() {
  char buf[8];
  itoa(servoAngle, buf, 10);
  client.publish(T_SERVO_ST.c_str(), buf, true);
  Serial.printf("[PUB] %s -> %s\n", T_SERVO_ST.c_str(), buf);
}

// ---------- Set aktuator ----------
void setBuzzer(bool on) {
  buzzerOn = on;
  writeBuzzer(on);
  publishBuzzer();
}

void setServo(int angle) {
  servoAngle = constrain(angle, 0, 180);
  servo.write(servoAngle);
  publishServo();
}

// Logika mode AUTO: suhu > 35 -> buzzer ON + servo 90; selain itu buzzer OFF + servo 0
void applyAuto(float t) {
  if (isnan(t)) return;
  bool hot = t > SUHU_BATAS;
  int targetServo = hot ? SERVO_VENT : SERVO_OFF;
  if (buzzerOn != hot) setBuzzer(hot);
  if (servoAngle != targetServo) setServo(targetServo);
}

// ---------- Callback MQTT ----------
void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();
  Serial.printf("[RX ] %s -> %s\n", topic, msg.c_str());

  String tp = String(topic);

  // --- LED & PWM (selalu aktif) ---
  if (tp == T_LED_CMD) {
    if (msg == "ON") {
      if (pwmValue == 0) pwmValue = 255;
      setBrightness(pwmValue);
      publishLedStatus(true);
    } else if (msg == "OFF") {
      setBrightness(0);
      publishLedStatus(false);
    }
  } else if (tp == T_PWM) {
    pwmValue = constrain(msg.toInt(), 0, 255);
    setBrightness(pwmValue);
    publishLedStatus(pwmValue > 0);

  // --- Mode ---
  } else if (tp == T_MODE) {
    if (msg == "AUTO") {
      modeAuto = true;
      publishMode();
      applyAuto(lastTemp);   // langsung terapkan sesuai suhu terakhir
    } else if (msg == "MANUAL") {
      modeAuto = false;
      publishMode();
    }

  // --- Buzzer & Servo (hanya mode MANUAL) ---
  } else if (tp == T_BUZZER) {
    if (modeAuto) {
      Serial.println("[INFO] Mode AUTO: perintah buzzer diabaikan");
      publishBuzzer();       // kembalikan status asli ke dashboard
    } else if (msg == "ON" || msg == "OFF") {
      setBuzzer(msg == "ON");
    }
  } else if (tp == T_SERVO) {
    if (modeAuto) {
      Serial.println("[INFO] Mode AUTO: perintah servo diabaikan");
      publishServo();
    } else {
      setServo(msg.toInt());
    }
  }
}

void setupWifi() {
  Serial.print("Connecting WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASS, 6);
  while (WiFi.status() != WL_CONNECTED) {
    delay(250);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

unsigned long lastReconnect = 0;

// Satu kali percobaan konek (tidak memblokir program)
void tryReconnect() {
  String clientId = String("esp32-") + NIM + "-" + String(random(0xffff), HEX);
  Serial.print("Connecting MQTT...");
  if (client.connect(clientId.c_str())) {
    Serial.println("connected");
    client.subscribe(T_LED_CMD.c_str());
    client.subscribe(T_PWM.c_str());
    client.subscribe(T_MODE.c_str());
    client.subscribe(T_BUZZER.c_str());
    client.subscribe(T_SERVO.c_str());
    // kirim status awal
    publishLedStatus(ledOn);
    publishMode();
    publishBuzzer();
    publishServo();
  } else {
    Serial.printf("failed rc=%d, coba lagi 5 detik\n", client.state());
  }
}

void setup() {
  Serial.begin(115200);

  // LED PWM
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PIN, LED_FREQ, LED_RES);
#if BUZZER_PWM
  ledcAttach(BUZZER_PIN, BUZZER_FREQ, BUZZER_RES);
#endif
#else
  ledcSetup(LED_CH, LED_FREQ, LED_RES);
  ledcAttachPin(LED_PIN, LED_CH);
#if BUZZER_PWM
  ledcSetup(BUZZER_CH, BUZZER_FREQ, BUZZER_RES);
  ledcAttachPin(BUZZER_PIN, BUZZER_CH);
#endif
#endif
  setBrightness(0);
#if !BUZZER_PWM
  pinMode(BUZZER_PIN, OUTPUT);
#endif
  writeBuzzer(false);

  // Servo
  ESP32PWM::allocateTimer(0);
  servo.setPeriodHertz(50);
  servo.attach(SERVO_PIN, 500, 2400);
  servo.write(0);

  dht.begin();
  setupWifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
  client.setSocketTimeout(3);
  client.setKeepAlive(3600);  // besar, supaya tidak putus saat simulasi lambat
}

unsigned long lastRead = 0;
const unsigned long READ_INTERVAL = 2000;  // cek suhu untuk logika AUTO

void loop() {
  unsigned long now = millis();

  // MQTT: reconnect tanpa memblokir
  if (!client.connected()) {
    if (now - lastReconnect >= 5000) {
      lastReconnect = now;
      tryReconnect();
    }
  } else {
    client.loop();
  }

  // Baca suhu tiap 2 detik; mode AUTO langsung bereaksi
  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;
    float t = dht.readTemperature();
    if (!isnan(t)) {
      lastTemp = t;
      if (modeAuto) applyAuto(t);
    } else {
      Serial.println("Gagal membaca DHT22");
    }
  }

  // Publish suhu & alarm tiap 5 detik
  if (now - lastPublish >= INTERVAL) {
    lastPublish = now;
    if (isnan(lastTemp)) return;
    float t = lastTemp;

    if (client.connected()) {
      char buf[10];
      dtostrf(t, 4, 1, buf);
      client.publish(T_SUHU.c_str(), buf);
      Serial.printf("[PUB] %s -> %s\n", T_SUHU.c_str(), buf);

      // Alarm suhu (Level 2)
      if (t > SUHU_BATAS) {
        String alarmMsg = String("ALARM: Suhu ") + buf + " C melebihi 35 C";
        client.publish(T_ALARM.c_str(), alarmMsg.c_str());
        Serial.printf("[PUB] %s -> %s\n", T_ALARM.c_str(), alarmMsg.c_str());
        alarmActive = true;
      } else if (alarmActive) {
        client.publish(T_ALARM.c_str(), "NORMAL");
        alarmActive = false;
      }
    } else {
      Serial.printf("[OFFLINE] suhu %.1f C\n", t);
    }
  }
}