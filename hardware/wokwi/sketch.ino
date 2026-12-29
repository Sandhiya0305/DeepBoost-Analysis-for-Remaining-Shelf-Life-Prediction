#include <Arduino.h>
#include <DHTesp.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// Browser-only Wokwi firmware. No Wi-Fi, backend, PlatformIO or secrets needed.
static constexpr uint8_t DHT_PIN = 4;
static constexpr uint8_t DS18B20_PIN = 5;
static constexpr uint8_t PH_POT_PIN = 34;
static constexpr uint32_t SAMPLE_INTERVAL_MS = 3000;
static constexpr size_t HISTORY_SIZE = 5;

DHTesp dht;
OneWire oneWire(DS18B20_PIN);
DallasTemperature ds18b20(&oneWire);
float temperatures[HISTORY_SIZE] = {4, 4, 4, 4, 4};
size_t samples = 0;
uint32_t lastSample = 0;

float readPHProxy() {
  // Potentiometer simulates the analog output of a pH interface.
  // This mapping is a test proxy, not a calibrated pH measurement.
  const int raw = analogRead(PH_POT_PIN);
  const float voltage = raw * (3.3f / 4095.0f);
  return constrain(7.0f + (2.5f - voltage) * 3.5f, 0.0f, 14.0f);
}

void addTemperature(float value) {
  if (samples < HISTORY_SIZE) temperatures[samples++] = value;
  else {
    for (size_t i = 1; i < HISTORY_SIZE; ++i) temperatures[i - 1] = temperatures[i];
    temperatures[HISTORY_SIZE - 1] = value;
  }
}

void printJson(float ph, float humidity) {
  Serial.println("{");
  Serial.println("  \"variety\": \"Banana\",");
  Serial.println("  \"shelf\": \"WOKWI-ESP32-01\",");
  Serial.printf("  \"ph\": %.2f,\n", ph);
  // RH is temporarily mapped to the backend's moisture field; not food moisture.
  Serial.printf("  \"moisture\": %.3f,\n", constrain(humidity / 100.0f, 0.0f, 1.0f));
  Serial.print("  \"temperatures\": [");
  for (size_t i = 0; i < HISTORY_SIZE; ++i) {
    if (i) Serial.print(", ");
    Serial.printf("%.2f", temperatures[i]);
  }
  Serial.println("]");
  Serial.println("}");
}

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);
  dht.setup(DHT_PIN, DHTesp::DHT22);
  ds18b20.begin();
  Serial.println();
  Serial.println("==================================");
  Serial.println(" SpoilSense AI | Wokwi Sensor Node");
  Serial.println("==================================");
  Serial.println("No backend required. Change sensor sliders while running.");
}

void loop() {
  if (millis() - lastSample < SAMPLE_INTERVAL_MS) return;
  lastSample = millis();

  ds18b20.requestTemperatures();
  const float productTemp = ds18b20.getTempCByIndex(0);
  const TempAndHumidity air = dht.getTempAndHumidity();

  if (!isfinite(productTemp) || productTemp == DEVICE_DISCONNECTED_C ||
      !isfinite(air.humidity) || air.humidity < 0 || air.humidity > 100) {
    Serial.println("[ERROR] Invalid sensor reading; check diagram wiring.");
    return;
  }

  addTemperature(productTemp);
  if (samples > 0 && samples < HISTORY_SIZE) {
    for (size_t i = samples; i < HISTORY_SIZE; ++i) temperatures[i] = temperatures[samples - 1];
  }

  const float ph = readPHProxy();
  Serial.println();
  Serial.println("----------------------------------");
  Serial.printf("Product temperature : %.2f C\n", productTemp);
  Serial.printf("Ambient temperature : %.2f C\n", air.temperature);
  Serial.printf("Relative humidity    : %.1f %%\n", air.humidity);
  Serial.printf("pH input (proxy)     : %.2f\n", ph);
  Serial.println("Payload preview (not sent to API):");
  printJson(ph, air.humidity);
}
