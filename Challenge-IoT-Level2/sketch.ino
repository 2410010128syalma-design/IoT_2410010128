#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

#define NIM "2410010128"

// ====== WiFi & Broker ======
const char* WIFI_SSID = "Wokwi-GUEST";
const char* WIFI_PASS = "";
const char* MQTT_SERVER = "broker.emqx.io";
const int   MQTT_PORT = 1883;

// ====== Pin ======
#define DHT_PIN  15
#define DHT_TYPE DHT22
#define LED_PIN  2

// ====== PWM (LEDC) ======
#define PWM_FREQ 5000
#define PWM_RES  8        // 8 bit -> 0..255
#define PWM_CH   0        // dipakai untuk core ESP32 versi 2.x

// ====== Ambang alarm ======
#define SUHU_ALARM 35.0

// ====== Topik ======
const String T_SUHU       = String("iot/") + NIM + "/sensor/suhu";
const String T_LED_CMD    = String("iot/") + NIM + "/aktuator/led";
const String T_LED_STATUS = String("iot/") + NIM + "/status/led";
const String T_PWM        = String("iot/") + NIM + "/aktuator/pwm";
const String T_ALARM      = String("iot/") + NIM + "/alarm/suhu";

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublish = 0;
const unsigned long INTERVAL = 5000;  // 5 detik

int  pwmValue = 255;      // kecerahan terakhir dari slider (default penuh)
bool alarmActive = false;

// Tulis duty cycle ke LED (kompatibel core 2.x dan 3.x)
void setBrightness(int duty) {
#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcWrite(LED_PIN, duty);
#else
  ledcWrite(PWM_CH, duty);
#endif
}

void publishLedStatus(bool on) {
  client.publish(T_LED_STATUS.c_str(), on ? "ON" : "OFF", true);
  Serial.printf("[PUB] %s -> %s\n", T_LED_STATUS.c_str(), on ? "ON" : "OFF");
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();
  Serial.printf("[RX ] %s -> %s\n", topic, msg.c_str());

  String tp = String(topic);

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
    int v = constrain(msg.toInt(), 0, 255);
    pwmValue = v;
    setBrightness(v);
    Serial.printf("[PWM] duty = %d\n", v);
    publishLedStatus(v > 0);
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

void reconnect() {
  while (!client.connected()) {
    String clientId = String("esp32-") + NIM + "-" + String(random(0xffff), HEX);
    Serial.print("Connecting MQTT...");
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      client.subscribe(T_LED_CMD.c_str());
      client.subscribe(T_PWM.c_str());
      publishLedStatus(false);
    } else {
      Serial.printf("failed rc=%d, retry 3s\n", client.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);

#if ESP_ARDUINO_VERSION_MAJOR >= 3
  ledcAttach(LED_PIN, PWM_FREQ, PWM_RES);
#else
  ledcSetup(PWM_CH, PWM_FREQ, PWM_RES);
  ledcAttachPin(LED_PIN, PWM_CH);
#endif
  setBrightness(0);

  dht.begin();
  setupWifi();
  client.setServer(MQTT_SERVER, MQTT_PORT);
  client.setCallback(callback);
}

void loop() {
  if (!client.connected()) reconnect();
  client.loop();

  unsigned long now = millis();
  if (now - lastPublish >= INTERVAL) {
    lastPublish = now;
    float t = dht.readTemperature();
    if (isnan(t)) {
      Serial.println("Gagal membaca DHT22");
      return;
    }

    char buf[10];
    dtostrf(t, 4, 1, buf);
    client.publish(T_SUHU.c_str(), buf);
    Serial.printf("[PUB] %s -> %s\n", T_SUHU.c_str(), buf);

    // ====== Alarm suhu ======
    if (t > SUHU_ALARM) {
      String alarmMsg = String("ALARM: Suhu ") + buf + " C melebihi 35 C";
      client.publish(T_ALARM.c_str(), alarmMsg.c_str());
      Serial.printf("[PUB] %s -> %s\n", T_ALARM.c_str(), alarmMsg.c_str());
      alarmActive = true;
    } else if (alarmActive) {
      client.publish(T_ALARM.c_str(), "NORMAL");
      Serial.printf("[PUB] %s -> NORMAL\n", T_ALARM.c_str());
      alarmActive = false;
    }
  }
}