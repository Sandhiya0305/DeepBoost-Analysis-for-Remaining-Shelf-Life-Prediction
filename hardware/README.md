# SpoilSense hardware and simulation

## Target hardware
- ESP32 DevKit V1
- DS18B20 probe for storage/product temperature
- DHT22 for ambient temperature and relative humidity
- Analog pH interface board on GPIO34
- Wokwi potentiometer as a pH-signal stand-in during circuit simulation

DHT22 humidity is sent as a 0..1 moisture proxy because the existing API has no humidity field. It is not a direct measurement of food moisture. The pH conversion is a placeholder and must be calibrated with pH 4, 7 and 10 buffer solutions. HX711/load-cell integration is deferred because the current API has no weight field.

## Wiring
| Module | ESP32 |
|---|---|
| DHT22 DATA | GPIO 4 |
| DS18B20 DQ | GPIO 5 |
| pH analog output / Wokwi potentiometer SIG | GPIO 34 |
| VCC | 3V3 |
| GND | GND |

A physical DS18B20 bus needs a 4.7 kOhm pull-up between DQ and 3V3 unless the module already includes one.

## Wokwi / PlatformIO
Open this folder in Wokwi using diagram.json. For a local firmware build, install VS Code and PlatformIO, then:
1. Copy esp32/include/secrets.example.h to esp32/include/secrets.h.
2. Enter Wi-Fi credentials and your computer's LAN IP in API_BASE_URL. Do not use localhost for a Wi-Fi-connected ESP32.
3. Start the backend from backend with: uvicorn main:app --host 0.0.0.0 --port 8000
4. Build and upload the PlatformIO project in hardware/esp32; use serial monitor at 115200 baud.

## Software-only simulation
From repository root, with the backend running:
python -m pip install requests
python simulator/virtual_sensor.py --scenario normal
python simulator/virtual_sensor.py --scenario warm --count 20
python simulator/virtual_sensor.py --scenario cold-chain-break --count 30

Use --count 0 for continuous operation. The simulator uses a fixed seed for repeatable readings.

## API payload
The node posts to POST /api/predict using the backend's current schema: variety, shelf, ph, moisture, temperatures (five values). The current response field is predicted_days. This exercises the existing prediction/physics fallback; it is not a validated food-safety measurement.
