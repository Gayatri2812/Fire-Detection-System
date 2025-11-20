#include <SPI.h>
#include <LoRa.h>
#include <Adafruit_Sensor.h>
#include <DHT.h>
#include <TinyGPS++.h>
#include <HardwareSerial.h>
#include "esp_sleep.h"

// LoRa Pins
#define SS 5
#define RST 14
#define DIO0 26

// DHT11
#define DHTPIN 4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// Flame Sensor
#define FLAME_SENSOR_PIN 32

// MQ-9 Gas Sensor
#define MQ9_PIN 34

// MQ-9 Constants
#define A_CO 100
#define B_CO 2.5

// GPS Serial Setup
HardwareSerial gpsSerial(1);
#define GPS_RX 16
#define GPS_TX 17
TinyGPSPlus gps;

// Fire Thresholds
#define TEMP_THRESHOLD 30.0
#define GAS_THRESHOLD 4.0
#define FLAME_DETECTED LOW

// Inbuilt LED
#define LED_PIN 2

// Sleep Time
#define SLEEP_DURATION_US 10e6

void setup() {
  Serial.begin(115200);
  dht.begin();
  pinMode(FLAME_SENSOR_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, HIGH);  // Turn ON LED during active mode

  // GPS Serial Start
  gpsSerial.begin(9600, SERIAL_8N1, GPS_RX, GPS_TX);

  // LoRa Start
  LoRa.setPins(SS, RST, DIO0);
  if (!LoRa.begin(865E6)) {
    Serial.println("❌ LoRa Init Failed!");
    while (1)
      ;
  }
  Serial.println("✅ LoRa Ready!");
}

void loop() {
  // Read Sensors
  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();
  int flameStatus = digitalRead(FLAME_SENSOR_PIN);
  int gasRaw = analogRead(MQ9_PIN);
  float gasConcentration = A_CO * pow((float)gasRaw / 4095, B_CO);

  // Check GPS Data
  while (gpsSerial.available()) {
    gps.encode(gpsSerial.read());
  }


  String gpsData;
  if (gps.location.isValid()) {
    gpsData = String(gps.location.lat(), 6) + "," + String(gps.location.lng(), 6);
  } else {
    gpsData = "NO FIX";
  }

  // Fire Logic
  bool fireDetected = (temperature >= TEMP_THRESHOLD) && (gasConcentration >= GAS_THRESHOLD) && (flameStatus == FLAME_DETECTED);

  String flameText = (flameStatus == FLAME_DETECTED) ? "🔥 Flame Detected" : "✅ No Flame";

  // Serial Output
  Serial.print("🌡 Temp: ");
  Serial.print(temperature);
  Serial.print("°C | ");
  Serial.print("💧 Humidity: ");
  Serial.print(humidity);
  Serial.print("% | ");
  Serial.print("🔥 Flame: ");
  Serial.print(flameText);
  Serial.print(" | ");
  Serial.print("🛢 Gas: ");
  Serial.print(gasConcentration, 2);
  Serial.print(" ppm | ");
  Serial.print("📍 GPS: ");
  Serial.print(gpsData);
  Serial.print(" | ");
  if (fireDetected) {
    Serial.println("🚨🔥 FIRE DETECTED!");
  } else {
    Serial.println("✅ Normal Conditions.");
  }

  // Prepare LoRa message
  String message = "C1," + String(temperature) + "," + String(humidity) + "," + String(gasConcentration, 2) + "," + String(flameStatus) + "," + (fireDetected ? "FIRE" : "SAFE") + "," + gpsData;

  // Send via LoRa
  LoRa.beginPacket();
  LoRa.print(message);
  LoRa.endPacket();
  Serial.println("📤 Data sent over LoRa!");

  // Put LoRa to sleep
  LoRa.sleep();
  Serial.println("📴 LoRa module sleeping...");

  // Turn off built-in LED
  digitalWrite(LED_PIN, LOW);

  // Enter Light Sleep
  Serial.println("💤 Entering ESP32 light sleep for 10 seconds...");
  esp_sleep_enable_timer_wakeup(SLEEP_DURATION_US);  
  esp_light_sleep_start();                           

  // Wakeup
  Serial.println("🔋 ESP32 woke up!");
  digitalWrite(LED_PIN, HIGH);  
}