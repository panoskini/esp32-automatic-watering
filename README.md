# ESP32 Automatic Watering System

An automatic plant watering system built on the ESP32 in C++. It monitors temperature, humidity and light, opens a servo-driven valve when the plant needs water, and can be monitored and controlled remotely from the Blynk mobile app.

Developed as my degree thesis at the Democritus University of Thrace and simulated in Wokwi.

▶ **Run the simulation:** (https://wokwi.com/projects/440595514488173569)

![Circuit diagram]
<img width="1236" height="1088" alt="Screenshot 2026-11-29 174659" src="https://github.com/user-attachments/assets/897f7e80-51b5-4b09-82ee-837795fdcfc2" />

## Features
- **Automatic watering** based on humidity and light levels
- **Fail-safe mode:** emergency watering if humidity drops below 15%
- **Manual mode** from the Blynk app, with a button to start and stop watering
- **Alerts:** a red LED for abnormal temperature and a yellow LED for abnormal humidity
- **Live data** (temperature, humidity, alerts, watering status) sent to the Blynk dashboard
- Serial monitor output for debugging

## How it works
The ESP32 reads its sensors every 2 seconds and decides what to do:

| Condition | Action |
|---|---|---|
| Humidity below 15% | Emergency watering starts (fail-safe) |
| Light is low **and** humidity is 25% or less | Watering starts |
| Humidity reaches 40% | Watering stops |
| Manual mode on (Blynk) | Automatic logic is disabled and the user controls the valve |

Alerts are independent of watering:
- Red LED on if temperature is below -5 °C or above 40 °C
- Yellow LED on if humidity is below 10% or above 60%

The valve is simulated with a servo motor (0° = closed, 90° = open).

> **Note:** Wokwi has no soil moisture sensor, so the DHT22 humidity reading is used to represent soil moisture in the simulation. On real hardware this would be replaced by a soil moisture sensor.

## Components
| Component | Pin | Purpose |
|---|---|---|
| ESP32 | - | Microcontroller with Wi-Fi |
| DHT22 | GPIO 16 | Humidity reading |
| DS18B20 | GPIO 4 | Temperature reading |
| Light sensor (LDR) | GPIO 34 | Light level |
| Servo motor | GPIO 13 | Water valve |
| Red LED | GPIO 26 | Temperature alert |
| Yellow LED | GPIO 25 | Humidity alert |

## Built with
- C++ (Arduino framework for ESP32)
- Libraries: DHTesp, BlynkSimpleEsp32, ESP32Servo, OneWire, DallasTemperature
- Blynk IoT platform
- Wokwi simulator

## Setup
1. Open the Wokwi project link above.
2. Create a Blynk template with datastreams V0 (temperature), V1 (humidity), V2 and V3 (alerts), V5 (manual mode) and V6 (manual watering).
3. Put your own Blynk template ID and auth token in the code.
4. Run the simulation.

## Possible improvements
- Use a real soil moisture sensor on physical hardware
- Replace the servo with a relay and a water pump
- Add a water-level sensor and a watering schedule
- Log data over time
