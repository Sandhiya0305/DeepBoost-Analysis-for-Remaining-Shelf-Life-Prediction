#include <Arduino.h>
#include <WiFi.h>
#include <HTTPClient.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <DHTesp.h>
#if __has_include("secrets.h")
#include "secrets.h"
#else
#include "secrets.example.h"
#endif

static constexpr uint8_t DHT_PIN = 4;
static constexpr uint8_t DS18B20_PIN = 5;
static constexpr uint8_t PH_PIN = 34;
static constexpr uint32_t SEND_INTERVAL_MS = 15000;
static constexpr size_t HISTORY_SIZE = 5;

DHTesp dht;
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
float temperatureHistory[HISTORY_SIZE] = {4, 4, 4, 4, 4};
size_t historyCount = 0;
uint32_t lastSend = 0;

float readPH() {
  // Placeholder only. Calibrate using pH 4, 7 and 10 buffer solutions.
  const int raw = analogRead(PH_PIN);
  const float voltage = raw * (3.3f / 4095.0f);
  return constrain(7.0f + (2.5f - voltage) * 3.5f, 0.0f, 14.0f);
}

void connectWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); }
  Serial.println();
  Serial.print("Connected: ");
  Serial.println(WiFi.localIP());
}

void pushTemperature(float value) {
  if (!isfinite(value) || value < -40 || value > 85) return;
  if (historyCount < HISTORY_SIZE) temperatureHistory[historyCount++] = value;
  else {
    for (size_t i = 1; i < HISTORY_SIZE; ++i) temperatureHistory[i - 1] = temperatureHistory[i];
    temperatureHistory[HISTORY_SIZE - 1] = value;
  }
}

void sendReading(float humidity) {
  if (WiFi.status() != WL_CONNECTED) connectWiFi();
  String payload = "{\"variety\":\"Banana\",\"shelf\":\"ESP32-01\",\"ph\":" +
    String(readPH(), 2) + ",\"moisture\":" +
    String(constrain(humidity / 100.0f, 0.0f, 1.0f), 3) + ",\"temperatures\":[";
  for (size_t i = 0; i < HISTORY_SIZE; ++i) {
    if (i) payload += ",";
    payload += String(temperatureHistory[i], 2);
  }
  payload += "]}";
  HTTPClient http;
  http.begin(String(API_BASE_URL) + "/api/predict");
  http.addHeader("Content-Type", "application/json");
  const int code = http.POST(payload);
  Serial.printf("POST %d | RH %.1f%% | pH %.2f\n", code, humidity, readPH());
  if (code > 0) Serial.println(http.getString());
  else Serial.printf("HTTP error: %s\n", http.errorToString(code).c_str());
  http.end();
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  dht.setup(DHT_PIN, DHTesp::DHT22);
  ds18b20.begin();
  connectWiFi();
  Serial.println("SpoilSense ESP32 sensor node ready");
}

void loop() {
  if (millis() - lastSend < SEND_INTERVAL_MS) { delay(100); return; }
  lastSend = millis();
  ds18b20.requestTemperatures();
  const float temperature = ds18b20.getTempCByIndex(0);
  const TempAndHumidity air = dht.getTempAndHumidity();
  if (!isfinite(temperature) || temperature == DEVICE_DISCONNECTED_C ||
      !isfinite(air.humidity) || air.humidity < 0 || air.humidity > 100) {
    Serial.println("Invalid sensor read; skipping upload");
    return;
  }
  pushTemperature(temperature);
  if (historyCount > 0 && historyCount < HISTORY_SIZE)
    for (size_t i = historyCount; i < HISTORY_SIZE; ++i) temperatureHistory[i] = temperatureHistory[historyCount - 1];
  sendReading(air.humidity);
}
