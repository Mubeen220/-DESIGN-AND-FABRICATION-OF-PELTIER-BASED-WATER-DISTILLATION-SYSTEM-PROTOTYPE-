// =====================================================================
//  Peltier-Based Water Distillation System - Master Controller
//  Board: Arduino Mega 2560
//
//  - Reads tank levels, DS18B20 temperatures and water quality (TDS, turbidity, pH)
//  - Drives relays: dirty-water pump, 400 W heater, Peltier (TEC1-12706), clean-water pump
//  - RFID (MFRC522) smart-card dispensing: fixed 6 s dose per authorised card
//  - After every card has collected water -> "Clean Tank!" alarm until reset
//  - Streams a "<v1,...,v9>" packet over Serial2 to the ESP32 Firebase bridge
//
//  Dirty-water pump, heater and Peltier relays are active-LOW (LOW = ON).
//  The clean-water pump output is driven HIGH to dispense, as in the original
//  wiring; check the polarity of your own relay board before use.
// =====================================================================

#include <OneWire.h>
#include <DallasTemperature.h>
#include <SPI.h>
#include <MFRC522.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ----- PIN DEFINITIONS -----
const int DIRTY_WATER_SENSOR_PIN     = A4;
const int PROCESSING_TANK_SENSOR_PIN = A3;
const int CLEAN_TANK_SENSOR_PIN      = A2;
const int TDS_SENSOR_PIN             = A0;
const int TURBIDITY_SENSOR_PIN       = A1;
const int PH_SENSOR_PIN              = A5;

const int DIRTY_WATER_PUMP_PIN      = 23;
const int HEATER_PIN                = 25;
const int PELTIER_PIN               = 27;
const int CLEAN_WATER_PUMP_PIN      = 29;
const int BUZZER_PIN                = 31;
const int RESET_BUTTON_PIN          = 30;

// RFID module pins
const int RFID_RST_PIN = 3;
const int RFID_SS_PIN  = 53;

// ----- WATER QUALITY SETTINGS -----
#define ADC_RESOLUTION 1024.0
#define VOLTAGE_REF    5.0
#define TDS_FACTOR     0.5
#define PH_7_VOLTAGE   2.5
#define PH_SLOPE       -5.7
#define TURBIDITY_CLEAR_VOLTAGE 4.2
#define TURBIDITY_MUDDY_VOLTAGE 2.5

// ----- THRESHOLDS & TIMINGS -----
const int Dirty_Water_Level_TH     = 500;
const int Process_Water_Level_TH   = 500;
const int Clean_Water_Level_TH     = 500;
#define PROCESSING_WATER_TEMP_THRESHOLD 80.0
const unsigned long DISPENSE_DURATION       = 6000;
const unsigned long BUZZER_INTERVAL         = 500;
const unsigned long WATER_QUALITY_INTERVAL  = 1000;

// Transmission interval for serial
const unsigned long SEND_INTERVAL = 2000;
const unsigned long ESP32_BAUD    = 115200;   // must match Serial2.begin() on the ESP32

// ----- DS18B20 ORDER ON THE 1-WIRE BUS -----
// Index order depends on sensor ROM addresses; verify on your hardware.
const uint8_t TEMP_IDX_PROCESSING   = 0;
const uint8_t TEMP_IDX_PELTIER_COLD = 1;
const uint8_t TEMP_IDX_PELTIER_HOT  = 2;

// ----- RFID AUTHORIZATION -----
// Replace with the UIDs of your own cards (uppercase hex, no separators).
const int NUM_AUTHORIZED = 4;
String authorizedUIDs[NUM_AUTHORIZED] = {
  "A1B2C3D4",
  "11223344",
  "55667788",
  "99AABBCC"
};
bool hasCollectedWater[NUM_AUTHORIZED] = { false, false, false, false };
bool tankNeedsCleaning = false;

// ----- 1-Wire Temperature -----
#define ONE_WIRE_BUS 2
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature tempSensors(&oneWire);

MFRC522 mfrc522(RFID_SS_PIN, RFID_RST_PIN);
LiquidCrystal_I2C lcd(0x27, 20, 4);   // 20x4 I2C LCD

bool dispensingActive = false;
unsigned long dispenseStartTime = 0;
unsigned long lastWaterQualityReadTime = 0;
unsigned long buzzerStartTime = 0;
bool buzzerState = false;
unsigned long lastSendTime = 0;

// Latest computed values (shared by LCD and IoT packet)
float lastTdsValue = 0, lastTurbidityNTU = 0, lastPhValue = 7.0;
float lastProcessingTemp = 0, lastPeltierColdTemp = 0, lastPeltierHotTemp = 0;

void setup() {
  Serial.begin(9600);
  Serial2.begin(ESP32_BAUD);
  Wire.begin();
  tempSensors.begin();
  SPI.begin();
  mfrc522.PCD_Init();
  lcd.begin();
  lcd.backlight();

  // Initialize pins
  pinMode(DIRTY_WATER_PUMP_PIN, OUTPUT);
  pinMode(HEATER_PIN, OUTPUT);
  pinMode(PELTIER_PIN, OUTPUT);
  pinMode(CLEAN_WATER_PUMP_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RESET_BUTTON_PIN, INPUT_PULLUP);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Distillation Sys");
  delay(1000);
  lcd.clear();

  resetSystem();
}

void loop() {
  unsigned long now = millis();

  if (tankNeedsCleaning) {
    handleTankCleaning();
  } else {
    if (now - lastWaterQualityReadTime >= WATER_QUALITY_INTERVAL) {
      readWaterQualitySensors();
      lastWaterQualityReadTime = now;
    }

    int dirtyWaterLevel      = analogRead(DIRTY_WATER_SENSOR_PIN);
    int processingWaterLevel = analogRead(PROCESSING_TANK_SENSOR_PIN);
    int cleanTankLevel       = analogRead(CLEAN_TANK_SENSOR_PIN);
    (void)cleanTankLevel;

    tempSensors.requestTemperatures();
    lastProcessingTemp  = tempSensors.getTempCByIndex(TEMP_IDX_PROCESSING);
    lastPeltierColdTemp = tempSensors.getTempCByIndex(TEMP_IDX_PELTIER_COLD);
    lastPeltierHotTemp  = tempSensors.getTempCByIndex(TEMP_IDX_PELTIER_HOT);
    float processingTemp = lastProcessingTemp;

    // Control actuators (active-LOW relays)
    // Fill the processing tank while dirty water is available and the tank is low
    digitalWrite(DIRTY_WATER_PUMP_PIN, (dirtyWaterLevel > Dirty_Water_Level_TH && processingWaterLevel < Process_Water_Level_TH) ? LOW : HIGH);
    // Heat until the processing water reaches the threshold
    digitalWrite(HEATER_PIN, (processingWaterLevel > Process_Water_Level_TH && processingTemp <= PROCESSING_WATER_TEMP_THRESHOLD) ? LOW : HIGH);
    // Run the Peltier condenser once the water is hot enough to produce vapour
    digitalWrite(PELTIER_PIN, (processingWaterLevel > Process_Water_Level_TH && processingTemp > PROCESSING_WATER_TEMP_THRESHOLD) ? LOW : HIGH);

    handleRFIDAuthentication();

    if (dispensingActive && (now - dispenseStartTime >= DISPENSE_DURATION)) {
      digitalWrite(CLEAN_WATER_PUMP_PIN, LOW);
      dispensingActive = false;
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Dispense Done");
    }

    // Send data over Serial2
    if (now - lastSendTime >= SEND_INTERVAL) {
      sendSensorData();
      lastSendTime = now;
    }
  }
}

void readWaterQualitySensors() {
  int tdsRaw  = analogRead(TDS_SENSOR_PIN);
  int turbRaw = analogRead(TURBIDITY_SENSOR_PIN);
  int phRaw   = analogRead(PH_SENSOR_PIN);

  float tdsVoltage       = (tdsRaw / ADC_RESOLUTION) * VOLTAGE_REF;
  float turbidityVoltage = (turbRaw / ADC_RESOLUTION) * VOLTAGE_REF;
  float phVoltage        = (phRaw / ADC_RESOLUTION) * VOLTAGE_REF;

  lastTdsValue     = tdsVoltage * TDS_FACTOR * 1000;
  lastTurbidityNTU = (TURBIDITY_CLEAR_VOLTAGE - turbidityVoltage) * (3000.0 / (TURBIDITY_CLEAR_VOLTAGE - TURBIDITY_MUDDY_VOLTAGE));
  lastPhValue      = 7.0 + ((phVoltage - PH_7_VOLTAGE) / PH_SLOPE);

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("TDS: "); lcd.print(lastTdsValue, 2);
  lcd.setCursor(0, 1);
  lcd.print("Turb: "); lcd.print(lastTurbidityNTU, 2);
  lcd.setCursor(0, 2);
  lcd.print("pH: "); lcd.print(lastPhValue, 2);
}

void handleRFIDAuthentication() {
  if (mfrc522.PICC_IsNewCardPresent() && mfrc522.PICC_ReadCardSerial()) {
    String cardUID;
    for (byte i = 0; i < mfrc522.uid.size; i++) {
      if (mfrc522.uid.uidByte[i] < 0x10) cardUID += "0";   // keep 2 hex digits per byte
      cardUID += String(mfrc522.uid.uidByte[i], HEX);
    }
    cardUID.toUpperCase();

    int idx = -1;
    for (int i = 0; i < NUM_AUTHORIZED; i++) {
      if (authorizedUIDs[i] == cardUID) { idx = i; break; }
    }

    if (idx >= 0) {
      hasCollectedWater[idx] = true;
      if (allUsersCollected()) tankNeedsCleaning = true;

      lcd.clear(); lcd.setCursor(0, 0); lcd.print("Access Granted");
      lcd.setCursor(0, 1); lcd.print("Dispensing Water");
      lcd.setCursor(0, 2); lcd.print("For 6 Seconds");
      dispensingActive = true;
      dispenseStartTime = millis();
      digitalWrite(CLEAN_WATER_PUMP_PIN, HIGH);
    } else {
      lcd.clear(); lcd.setCursor(0, 0); lcd.print("Access Denied");
    }
    mfrc522.PICC_HaltA();
    mfrc522.PCD_StopCrypto1();
  }
}

bool allUsersCollected() {
  for (int i = 0; i < NUM_AUTHORIZED; i++) if (!hasCollectedWater[i]) return false;
  return true;
}

void handleTankCleaning() {
  digitalWrite(DIRTY_WATER_PUMP_PIN, HIGH);
  digitalWrite(HEATER_PIN, HIGH);
  digitalWrite(PELTIER_PIN, HIGH);
  digitalWrite(CLEAN_WATER_PUMP_PIN, HIGH);

  lcd.setCursor(0, 0);
  lcd.print("Clean Tank!         ");

  if (millis() - buzzerStartTime >= BUZZER_INTERVAL) {
    buzzerState = !buzzerState;
    digitalWrite(BUZZER_PIN, buzzerState);
    buzzerStartTime = millis();
  }

  if (digitalRead(RESET_BUTTON_PIN) == LOW) resetSystem();
}

void resetSystem() {
  memset(hasCollectedWater, false, sizeof(hasCollectedWater));
  tankNeedsCleaning = false;
  lcd.clear(); lcd.setCursor(0, 0); lcd.print("System Restarting");
  digitalWrite(BUZZER_PIN, LOW);
  delay(2000);
  lcd.clear();
}

// Packet format expected by the ESP32 bridge:
// <dirtyLevel,procLevel,cleanLevel,peltierHot,peltierCold,procTemp,tds,turbidity,ph>
void sendSensorData() {
  Serial2.print('<');
  Serial2.print(analogRead(DIRTY_WATER_SENSOR_PIN));     Serial2.print(',');
  Serial2.print(analogRead(PROCESSING_TANK_SENSOR_PIN)); Serial2.print(',');
  Serial2.print(analogRead(CLEAN_TANK_SENSOR_PIN));      Serial2.print(',');
  Serial2.print((int)lastPeltierHotTemp);                Serial2.print(',');
  Serial2.print((int)lastPeltierColdTemp);               Serial2.print(',');
  Serial2.print((int)lastProcessingTemp);                Serial2.print(',');
  Serial2.print((int)lastTdsValue);                      Serial2.print(',');
  Serial2.print((int)lastTurbidityNTU);                  Serial2.print(',');
  Serial2.print((int)lastPhValue);
  Serial2.println('>');
}
