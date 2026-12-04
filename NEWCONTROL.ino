#define BLYNK_TEMPLATE_ID "TMPL3bV50yf-z"
#define BLYNK_TEMPLATE_NAME "SMARTZONE"
#define BLYNK_AUTH_TOKEN "8D6x15v-9xJvGFR2DNGGNvWWSx_6c40D"

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <ESP8266WiFi.h>
#include <BlynkSimpleEsp8266.h>
#include <DHT.h>  // NEW: DHT Library

// WiFi credentials
#define WIFI_SSID "S20fe"
#define WIFI_PASSWORD "admin123"

// LCD setup
LiquidCrystal_I2C lcd(0x27, 16, 2);

// Pin definitions
#define sensorA D5
#define sensorB D6
#define relayZone1 D0
#define relayZone2 D7
#define relayZone3 D3
#define relayZone4 D8  
#define DHTPIN A0      // NEW: DHT11 on A0

// DHT Sensor Setup
#define DHTTYPE DHT11  // NEW
DHT dht(DHTPIN, DHTTYPE); // NEW

// Variables
int peopleCount = 0;
bool sensorA_triggered = false;
bool sensorB_triggered = false;
float temperature = 0;  // NEW
float humidity = 0;     // NEW

// Mode Control
bool isAutoMode = true;
bool manualZone1 = false;
bool manualZone2 = false;
bool manualZone3 = false;
bool manualZone4 = false;

BlynkTimer timer;

void setup() {
  Serial.begin(115200);

  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Smart Hall System");

  // Pin modes
  pinMode(sensorA, INPUT);
  pinMode(sensorB, INPUT);
  pinMode(relayZone1, OUTPUT);
  pinMode(relayZone2, OUTPUT);
  pinMode(relayZone3, OUTPUT);
  pinMode(relayZone4, OUTPUT);
  dht.begin();  // NEW: Start DHT sensor

  // Initial state (all relays OFF - active LOW)
  digitalWrite(relayZone1, HIGH);
  digitalWrite(relayZone2, HIGH);
  digitalWrite(relayZone3, HIGH);
  digitalWrite(relayZone4, HIGH);

  // Sync manual states
  manualZone1 = (digitalRead(relayZone1) == LOW);
  manualZone2 = (digitalRead(relayZone2) == LOW);
  manualZone3 = (digitalRead(relayZone3) == LOW);
  manualZone4 = (digitalRead(relayZone4) == LOW);

  // Connect to Wi-Fi and Blynk
  Blynk.begin(BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASSWORD);

  // Timers
  timer.setInterval(1000L, sendBlynkUpdates);       // Main updates
  timer.setInterval(2000L, readDHTSensor);         // NEW: DHT readings every 2s
}

void loop() {
  Blynk.run();
  timer.run();

  if (isAutoMode) {
    readSensors();
  }
  controlRelays();
}

// NEW: DHT Sensor Reading
void readDHTSensor() {
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
  
  if (isnan(humidity) humidity = 0;
  if (isnan(temperature)) temperature = 0;

  Blynk.virtualWrite(V10, temperature);  // Send to Blynk V10
  Blynk.virtualWrite(V11, humidity);     // Send to Blynk V11
}

void readSensors() {
  bool A = digitalRead(sensorA) == LOW;
  bool B = digitalRead(sensorB) == LOW;

  if (A && !sensorA_triggered) sensorA_triggered = true;
  if (B && !sensorB_triggered) sensorB_triggered = true;

  if (sensorA_triggered && sensorB_triggered) {
    if (A) peopleCount++;
    else if (B) peopleCount = max(0, peopleCount - 1);
    
    delay(500);
    sensorA_triggered = false;
    sensorB_triggered = false;
    updateLCD();
  }
}

void updateLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("P:");
  lcd.print(peopleCount);
  lcd.print(" ");
  lcd.print(isAutoMode ? "A" : "M");
  lcd.print(" T:");
  lcd.print(temperature, 1);
  lcd.print("C");
  
  lcd.setCursor(0, 1);
  lcd.print("Z1:");
  lcd.print(digitalRead(relayZone1) == LOW ? "ON " : "OFF");
  lcd.print(" H:");
  lcd.print(humidity, 0);
  lcd.print("%");
}

void controlRelays() {
  int zone1State, zone2State, zone3State, zone4State;

  if (isAutoMode) {
    // Automatic control
    zone1State = (peopleCount >= 1) ? LOW : HIGH;
    zone2State = (peopleCount >= 10) ? LOW : HIGH;
    zone3State = (peopleCount >= 20) ? LOW : HIGH;
    zone4State = (peopleCount >= 25) ? LOW : HIGH;  // NEW: Zone 4 at 25+ people
  } else {
    // Manual control
    zone1State = manualZone1 ? LOW : HIGH;
    zone2State = manualZone2 ? LOW : HIGH;
    zone3State = manualZone3 ? LOW : HIGH;
    zone4State = manualZone4 ? LOW : HIGH;
  }

  digitalWrite(relayZone1, zone1State);
  digitalWrite(relayZone2, zone2State);
  digitalWrite(relayZone3, zone3State);
  digitalWrite(relayZone4, zone4State);
}

void sendBlynkUpdates() {
  Blynk.virtualWrite(V0, peopleCount);
  Blynk.virtualWrite(V1, !digitalRead(relayZone1));
  Blynk.virtualWrite(V2, !digitalRead(relayZone2));
  Blynk.virtualWrite(V3, !digitalRead(relayZone3));
  Blynk.virtualWrite(V4, !digitalRead(relayZone4));
  Blynk.virtualWrite(V8, isAutoMode ? 1 : 0);
}

// Blynk Handlers (unchanged)
BLYNK_WRITE(V5) { manualZone1 = param.asInt(); if (!isAutoMode) controlRelays(); }
BLYNK_WRITE(V6) { manualZone2 = param.asInt(); if (!isAutoMode) controlRelays(); }
BLYNK_WRITE(V7) { manualZone3 = param.asInt(); if (!isAutoMode) controlRelays(); }
BLYNK_WRITE(V9) { manualZone4 = param.asInt(); if (!isAutoMode) controlRelays(); }
BLYNK_WRITE(V8) { isAutoMode = (param.asInt() == 1); updateLCD(); }