#define BLYNK_TEMPLATE_ID "TMPL4aHHr8JVb"
#define BLYNK_TEMPLATE_NAME "DHT ESP"
#define BLYNK_AUTH_TOKEN "X_l1KXiDcL4T4m3rzWkw0n0S1P8MkSV6"

#define DHT_PIN 16
#define YELLOW_LED_PIN  25
#define RED_LED_PIN     26 
#define LIGHT_SENSOR_PIN 34
#define SERVO_PIN 13
#define oneWireBus 4

#include "DHTesp.h"
#include <WiFi.h>
#include <BlynkSimpleEsp32.h>
#include <math.h>
#include <ESP32Servo.h>
#include <OneWire.h>
#include <DallasTemperature.h>

char auth[] = BLYNK_AUTH_TOKEN;
char ssid[] = "Wokwi-GUEST";
char pass[] = "";

DHTesp dhtSensor;
Servo myServo;

const int SERVO_CLOSED = 0;
const int SERVO_OPEN = 90;

bool manualOverride = false;
bool manualWatering = false;
bool isWatering = false;      

OneWire oneWire(oneWireBus);
DallasTemperature sensors(&oneWire);

void setup() {
  Serial.begin(115200);
  dhtSensor.setup(DHT_PIN, DHTesp::DHT22);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(YELLOW_LED_PIN, OUTPUT);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(YELLOW_LED_PIN, LOW);

  myServo.attach(SERVO_PIN);
  myServo.write(SERVO_CLOSED);
  delay(500);
  

  Blynk.begin(auth, ssid, pass);
  Serial.println("System started!");
  sensors.begin();
}

BLYNK_WRITE(V5) {
  manualOverride = param.asInt(); 
  
  Serial.println(manualOverride ? "Manual mode ACTIVATED" : "Manual mode DEACTIVATED");


  if (!manualOverride && manualWatering) {
    manualWatering = false;
    stopWatering();
    Blynk.virtualWrite(V6, 0);
  }
}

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

void startWatering() {
  isWatering = true;
  moveServo(SERVO_OPEN);
  Serial.println("Watering STARTED");
}

void stopWatering() {
  isWatering = false;
  moveServo(SERVO_CLOSED);
  Serial.println("Watering STOPPED");
}

void moveServo(int position) {
  myServo.write(position);
  delay(1000);
}

void loop() {
  Blynk.run();
  
  int raw_light = analogRead(LIGHT_SENSOR_PIN);
  int light = map(raw_light, 4063, 32, 0, 1000);
  
  sensors.requestTemperatures(); 
  float Temp = sensors.getTempCByIndex(0);
  
  TempAndHumidity data = dhtSensor.getTempAndHumidity();
  float Humidity = data.humidity;

  Serial.println("---");
  Serial.println("Temperature: " + String(Temp, 2) + "°C");
  Serial.println("Soil Humidity: " + String(Humidity, 1) + "%");
  Serial.println("Watering: " + String(isWatering ? "ACTIVE" : "INACTIVE"));
  Serial.println("---");

  if (Temp < -5 || Temp > 40) {
    digitalWrite(RED_LED_PIN, HIGH);
    Blynk.virtualWrite(V2, HIGH);
  } else {
    digitalWrite(RED_LED_PIN, LOW);
    Blynk.virtualWrite(V2, LOW);
  }

  if (Humidity < 10 || Humidity > 60) {
    digitalWrite(YELLOW_LED_PIN, HIGH);
    Blynk.virtualWrite(V3, HIGH);
  } else {
    digitalWrite(YELLOW_LED_PIN, LOW);
    Blynk.virtualWrite(V3, LOW);
  }

  Blynk.virtualWrite(V6, isWatering ? 1 : 0);
  
  if (!manualOverride) {
    if (!isWatering && Humidity < 15) {
      Serial.println("!!! FAIL-SAFE ACTIVATED !!!");
      Serial.println("CRITICAL: Humidity below 15% - Starting emergency watering!");
      startWatering();
    }
    else if (!isWatering && light < 165 && Humidity <= 25) {
      Serial.println("Starting watering: Low light AND Humidity below 25%");
      startWatering();
    }
    else if (isWatering && Humidity >= 40) {
      Serial.println("Stopping watering: Humidity reached 40%");
      stopWatering();
    }
    else if (isWatering) {
      Serial.println("Continuing watering: Humidity still below 40%");
    }
    else {
      Serial.println("No watering needed: Conditions not met");
    }
  }

  Blynk.virtualWrite(V0, Temp);
  Blynk.virtualWrite(V1, Humidity);
  Blynk.virtualWrite(V5, manualOverride ? 1 : 0);

  delay(2000);
}