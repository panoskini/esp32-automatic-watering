// BLYNK CONFIGURATION
#define BLYNK_TEMPLATE_ID "YOUR_BLYNK_ID"
#define BLYNK_TEMPLATE_NAME "YOUR_BLYNK_TEMPATE_NAME"
#define BLYNK_AUTH_TOKEN "YOUR_BLYNK_AUTH_TOKEN"

// PIN CONFIGURATION
#define DHT_PIN 16
#define YELLOW_LED_PIN  25
#define RED_LED_PIN     26 
#define LIGHT_SENSOR_PIN 34
#define SERVO_PIN 13
#define oneWireBus 4

// LIBRARY INCLUDES
#include "DHTesp.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <math.h>
#include <ESP32Servo.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// WI-FI AND BLYNK CREDENTIALS
char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Wokwi-GUEST";
char pass[] = "";

// OBJECT CREATION
DHTesp dhtSensor;
Servo myServo;

// SERVO MOTOR SETTINGS
const int SERVO_CLOSED = 0;
const int SERVO_OPEN = 90;

// SYSTEM VARIABLES
bool manualOverride = false;
bool manualWatering = false;
bool isWatering = false;      

// DS18B20 TEMPERATURE SENSOR CONFIGURATION
OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

// SETUP FUNCTION
void setup() {
  Serial.begin(115200);

  // Initialize sensors and configure LED pins
  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);

  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);

  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);

  // Initialize servo in the closed position
  myServo.attach(SERVO_PIN);
  myServo.write(SERVO_CLOSED);
  delay(500);

  // Connect to Wi-Fi and Blynk
  Blynk.begin(auth, ssid, pass);

  Serial.println("System started!");

  sensors.begin();
}

// BLYNK MANUAL MODE CONTROL (V5)
// Activates or deactivates manual control through the Blynk app.
BLYNK_WRITE(V5) {
  manualOverride = param.asInt(); 
  
  Serial.println(manualOverride ? "Manual mode ACTIVATED" : "Manual mode DEACTIVATED");

 // If manual mode is disabled during watering, stop the process.
  if (!manualOverride && manualWatering) {
    manualWatering = false;
    stopWatering();
    Blynk.virtualWrite(V6, 0);
  }
}

// BLYNK MANUAL WATERING CONTROL (V6)
// Allows the user to start or stop watering manually.
// This function only works when manual mode is enabled.
BLYNK_WRITE(V6) {
  if (manualOverride) { 
    manualWatering = param.asInt(); 
    
    if (manualWatering) {
      Serial.println("Manual watering STARTED");
      startWatering();
    } else {
      Serial.println("Manual watering STOPPED");
      stopWatering();
    }
  } else {
    Blynk.virtualWrite(V6, 0); 
  }
}

// WATERING FUNCTIONS
// Opens the servo valve and activates watering.
void startWatering() {
  isWatering = true;
  moveServo(SERVO_OPEN);
  Serial.println("Watering STARTED");
}

// Closes the servo valve and stops watering.
void stopWatering() {
  isWatering = false;
  moveServo(SERVO_CLOSED);
  Serial.println("Watering STOPPED");
}

// Moves the servo to the requested angle.
void moveServo(int position) {
  myServo.write(position);
  delay(1000);
}

// MAIN LOOP
void loop() {
  Blynk.run();

  // Read the light sensor and convert its value to a 0-1000 scale.
  int raw_light = analogRead(LIGHT_SENSOR_PIN);
  int light = map(raw_light, 4063, 32, 0, 1000);

  // Read temperature from the DS18B20 sensor.
  sensors.requestTemperatures();
  float Temp = sensors.getTempCByIndex(0);

  // Read humidity from the DHT22 sensor.
  TempAndHumidity data = dhtSensor.getTempAndHumidity();
  float Humidity = data.humidity;

  // SENSOR DATA DISPLAY
  Serial.println("---");
  Serial.println("Temperature: " + String(Temp, 2) + "°C");
  Serial.println("Soil Humidity: " + String(Humidity, 1) + "%");
  Serial.println("Watering: " + String(isWatering ? "ACTIVE" : "INACTIVE"));
  Serial.println("---");

  // TEMPERATURE ALERT
  // Activates the red LED if temperature is below -5°C or above 40°C.
  if (Temp < -5 || Temp > 40) {
    digitalWrite(RED_LED_PIN, HIGH);
    Blynk.virtualWrite(V2, HIGH);
  } else {
    digitalWrite(RED_LED_PIN, LOW);
    Blynk.virtualWrite(V2, LOW);
  }
  
  // HUMIDITY ALERT
  // Activates the yellow LED if humidity is outside the 10-60% range.
  if (Humidity < 10 || Humidity > 60) {
    digitalWrite(YELLOW_LED_PIN, HIGH);
    Blynk.virtualWrite(V3, HIGH);
  } else {
    digitalWrite(YELLOW_LED_PIN, LOW);
    Blynk.virtualWrite(V3, LOW);
  }
  
  // WATERING STATUS
  // Updates the watering indicator in the Blynk application.
  Blynk.virtualWrite(V6, isWatering ? 1 : 0);

  // AUTOMATIC WATERING SYSTEM
  // Automatic watering is disabled whenever manual mode is active.
  if (!manualOverride) {
    // Emergency watering starts if humidity drops below 15%.
    if (!isWatering && Humidity < 15) {
      Serial.println("!!! FAIL-SAFE ACTIVATED !!!");
      Serial.println("CRITICAL: Humidity below 15% - Starting emergency watering!");
      startWatering();
    }
    // Normal watering starts when light is low and humidity is 25% or less.
    else if (!isWatering && light < 165 && Humidity <= 25) {
      Serial.println("Starting watering: Low light AND Humidity below 25%");
      startWatering();
    }
    // Watering stops once humidity reaches 40%.
    else if (isWatering && Humidity >= 40) {
      Serial.println("Stopping watering: Humidity reached 40%");
      stopWatering();
    }
    // Continue watering while humidity remains below 40%.
    else if (isWatering) {
      Serial.println("Continuing watering: Humidity still below 40%");
    }
    else {
      Serial.println("No watering needed: Conditions not met");
    }
  }
  // SEND DATA TO BLYNK
  Blynk.virtualWrite(V0, Temp);
  Blynk.virtualWrite(V1, Humidity);
  Blynk.virtualWrite(V5, manualOverride ? 1 : 0);

  // Wait 2 seconds before the next sensor reading cycle.
  delay(2000);
}
