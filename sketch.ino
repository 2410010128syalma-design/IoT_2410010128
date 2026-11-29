#include <WiFi.h>
#include <PubSubClient.h>
#include <DHT.h>

// ====== GANTI DENGAN NIM ANDA ======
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

// ====== Topik ======
const String T_SUHU       = String("iot/") + 2410010128 + "/sensor/suhu";
const String T_LED_CMD    = String("iot/") + 2410010128 + "/aktuator/led";
const String T_LED_STATUS = String("iot/") + 2410010128 + "/status/led";

DHT dht(DHT_PIN, DHT_TYPE);
WiFiClient espClient;
PubSubClient client(espClient);

unsigned long lastPublish = 0;
const unsigned long INTERVAL = 5000;  // 5 detik

void publishLedStatus(bool on) {
  // retained = true supaya dashboard langsung tahu status terakhir
  client.publish(T_LED_STATUS.c_str(), on ? "ON" : "OFF", true);
  Serial.printf("[PUB] %s -> %s\n", T_LED_STATUS.c_str(), on ? "ON" : "OFF");
}

void callback(char* topic, byte* payload, unsigned int length) {
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];
  msg.trim();
  msg.toUpperCase();
  Serial.printf("[RX ] %s -> %s\n", topic, msg.c_str());

  if (String(topic) == T_LED_CMD) {
    if (msg == "ON") {
      digitalWrite(LED_PIN, HIGH);
      publishLedStatus(true);
    } else if (msg == "OFF") {
      digitalWrite(LED_PIN, LOW);
      publishLedStatus(false);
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

void reconnect() {
  while (!client.connected()) {
    String clientId = String("esp32-") + 2410010128 + "-" + String(random(0xffff), HEX);
    Serial.print("Connecting MQTT...");
    if (client.connect(clientId.c_str())) {
      Serial.println("connected");
      client.subscribe(T_LED_CMD.c_str());
      publishLedStatus(digitalRead(LED_PIN));
    } else {
      Serial.printf("failed rc=%d, retry 3s\n", client.state());
      delay(3000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);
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
  }
}