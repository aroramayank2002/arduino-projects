/*
 * IoT training 01 - publish a button's state over MQTT
 * =====================================================
 * board: LOLIN(WEMOS) D1 R2 & mini
 * Libraries: ESP8266WiFi (core), PubSubClient, ArduinoJson (7.x)
 *
 * What it does
 *   - Joins WiFi (credentials in secrets.h - copy secrets.example.h, never commit secrets.h).
 *   - Connects to the mosquitto broker from ~/dib/poc/home-assistant (docker compose),
 *     through its nginx front door on port 4034 (docs/md/nginx-reverse-proxy.md there:
 *     "what a real IoT device connects to"). The broker allows anonymous clients.
 *   - Reads the push button exactly like d1_mini_button (D6, INPUT_PULLUP, LOW = pressed,
 *     built-in LED on while pressed) and publishes "ON" while pressed, "OFF" when released,
 *     retained, so a new subscriber sees the current state straight away.
 *   - Publishes "online" to an availability topic, and the broker publishes "offline" for us
 *     (MQTT last will) if the board drops off.
 *   - Announces itself to Home Assistant (MQTT discovery) as a binary_sensor, so it shows up
 *     as device "D1 Mini Button" with no YAML.
 *
 * Wiring
 *   Same as d1_mini_button: button between D6 (GPIO12) and GND. No resistor - the internal
 *   pull-up is used, so pressed = LOW. (D6 is also HC-05 TX in
 *   docs/d1-mini-hc05-light-circuit.txt - move one of them when you add the HC-05.)
 *
 * Topics (DEVICE_ID = d1_mini_button)
 *   homeassistant/binary_sensor/d1_mini_button/state         ON | OFF        (retained)
 *   homeassistant/binary_sensor/d1_mini_button/availability  online | offline (retained)
 *   homeassistant/binary_sensor/d1_mini_button/config        discovery JSON  (retained)
 *
 * Watch it from the Mac:
 *   mosquitto_sub -h localhost -p 4034 -t 'homeassistant/binary_sensor/d1_mini_button/#' -v
 *   or MQTTX Web at http://localhost:4032 (Host=localhost, Port=4024, Path=/)
 *
 * Fill in before flashing: secrets.h (WiFi), and MQTT_HOST if the Mac's IP has changed:
 *   ipconfig getifaddr en0
 */
#include <ESP8266WiFi.h>
#include <PubSubClient.h>
#include <ArduinoJson.h>
#include "secrets.h"   // WIFI_SSID, WIFI_PASSWORD

/* ===== MQTT ===== */
const char* MQTT_HOST = "172.16.2.41";   // the Mac running docker compose (DHCP - may change)
const int   MQTT_PORT = 4034;            // nginx -> mosquitto:1883

/* ===== THIS DEVICE ===== */
#define DEVICE_ID "d1_mini_button"
const char* DEVICE_NAME      = "D1 Mini Button";
const char* UNIQUE_ID        = "d1-mini-button-01";   // keep stable once flashed (HA keys off it)
const char* FIRMWARE_VERSION = "1.0";

const char* TOPIC_STATE        = "homeassistant/binary_sensor/" DEVICE_ID "/state";
const char* TOPIC_AVAILABILITY = "homeassistant/binary_sensor/" DEVICE_ID "/availability";
const char* TOPIC_CONFIG       = "homeassistant/binary_sensor/" DEVICE_ID "/config";

/* ===== PINS ===== */
#define BUTTON_PIN D6          // to GND, internal pull-up
#define LED_PIN    LED_BUILTIN // active LOW

const unsigned long MQTT_RETRY_MS = 5000;

WiFiClient   wifiClient;
PubSubClient mqtt(wifiClient);

bool          pressed       = false;  // last state published
unsigned long lastMqttTryMs = 0;

void connectWifi() {
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.printf("WiFi: connecting to %s", WIFI_SSID);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.printf("\nWiFi: connected, IP %s, RSSI %d dBm\n",
                WiFi.localIP().toString().c_str(), WiFi.RSSI());
}

void publishDiscovery() {
  JsonDocument doc;
  doc["name"]               = nullptr;   // entity takes the device name
  doc["unique_id"]          = UNIQUE_ID;
  doc["state_topic"]        = TOPIC_STATE;
  doc["availability_topic"] = TOPIC_AVAILABILITY;
  doc["payload_on"]         = "ON";
  doc["payload_off"]        = "OFF";
  JsonObject dev   = doc["device"].to<JsonObject>();
  dev["identifiers"][0] = UNIQUE_ID;
  dev["name"]           = DEVICE_NAME;
  dev["model"]          = "D1 Mini + push button";
  dev["sw_version"]     = FIRMWARE_VERSION;

  char payload[512];
  serializeJson(doc, payload, sizeof(payload));
  mqtt.publish(TOPIC_CONFIG, payload, true);
}

void publishState() {
  mqtt.publish(TOPIC_STATE, pressed ? "ON" : "OFF", true);
  Serial.printf("MQTT: %s -> %s\n", TOPIC_STATE, pressed ? "ON" : "OFF");
}

// Non-blocking: one attempt every MQTT_RETRY_MS, so the button keeps working while offline.
void ensureMqtt() {
  if (mqtt.connected()) return;
  if (millis() - lastMqttTryMs < MQTT_RETRY_MS && lastMqttTryMs != 0) return;
  lastMqttTryMs = millis();

  String clientId = String(DEVICE_ID "-") + String(ESP.getChipId(), HEX);
  Serial.printf("MQTT: connecting to %s:%d as %s ... ", MQTT_HOST, MQTT_PORT, clientId.c_str());
  // last will: broker publishes retained "offline" if we vanish
  if (mqtt.connect(clientId.c_str(), TOPIC_AVAILABILITY, 0, true, "offline")) {
    Serial.println("ok");
    mqtt.publish(TOPIC_AVAILABILITY, "online", true);
    publishDiscovery();
    publishState();   // current state, in case it changed while we were offline
  } else {
    Serial.printf("failed, rc=%d (retry in %lus)\n", mqtt.state(), MQTT_RETRY_MS / 1000);
  }
}

// Button handling copied from d1_mini_button; only the MQTT publish on change is added.
void readButton() {
  bool nowPressed;
  if (digitalRead(BUTTON_PIN) == LOW) {
    // Button pressed
    digitalWrite(LED_PIN, LOW);   // Built-in LED is active LOW
    nowPressed = true;
  } else {
    // Button released
    digitalWrite(LED_PIN, HIGH);
    nowPressed = false;
  }

  if (nowPressed != pressed) {
    pressed = nowPressed;
    if (mqtt.connected()) publishState();
  }
}

void setup() {
  Serial.begin(115200);
  delay(100);
  Serial.println("\n01_mqtt_button_state");

  pinMode(BUTTON_PIN, INPUT_PULLUP);
  pinMode(LED_PIN, OUTPUT);
  pressed = digitalRead(BUTTON_PIN) == LOW;

  connectWifi();
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  mqtt.setBufferSize(512);       // discovery JSON is bigger than the 256-byte default
}

void loop() {
  readButton();
  ensureMqtt();
  mqtt.loop();
}
