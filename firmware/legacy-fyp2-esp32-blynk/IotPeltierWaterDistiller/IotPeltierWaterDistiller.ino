// =====================================================================
//  LEGACY (FYP-II) prototype firmware - single ESP32 + Blynk IoT
//  Superseded in FYP-III by the Arduino Mega controller + ESP32 Firebase bridge.
//  Kept for reference: DS18B20 temperatures, 3 water levels, TDS (median filter
//  + temperature compensation) and turbidity, shown on a 20x4 LCD and Blynk.
//
//  Credentials live in secrets.h (git-ignored). Copy secrets.example.h -> secrets.h.
// =====================================================================

#include "secrets.h"   // BLYNK_TEMPLATE_ID, BLYNK_TEMPLATE_NAME, BLYNK_AUTH_TOKEN, WIFI_SSID, WIFI_PASS

#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <BlynkSimpleEsp32.h>

#define ONE_WIRE_BUS 4
#define WATER_SENSOR_1 34
#define WATER_SENSOR_2 35
#define WATER_SENSOR_3 32
#define TdsSensorPin 36
#define TurbiditySensorPin 33
#define VREF 3.3   // analog reference voltage (Volt) of the ADC
#define SCOUNT 30  // sum of sample points

LiquidCrystal_I2C lcd(0x27, 20, 4);
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

char auth[] = BLYNK_AUTH_TOKEN;  // Blynk authentication token
char ssid[] = WIFI_SSID;         // WiFi SSID
char pass[] = WIFI_PASS;         // WiFi password

float temp1, temp2, temp3;
int level1, level2, level3;
float tdsValue = 0;
float turbidityValue = 0;
float temperature = 25;  // Current temperature for TDS compensation
int analogBuffer[SCOUNT];
int analogBufferTemp[SCOUNT];
int analogBufferIndex = 0;

unsigned long lastTime = 0;

// Median filtering algorithm
int getMedianNum(int bArray[], int iFilterLen) {
  int bTab[iFilterLen];
  for (byte i = 0; i < iFilterLen; i++)
    bTab[i] = bArray[i];
  int i, j, bTemp;
  for (j = 0; j < iFilterLen - 1; j++) {
    for (i = 0; i < iFilterLen - j - 1; i++) {
      if (bTab[i] > bTab[i + 1]) {
        bTemp = bTab[i];
        bTab[i] = bTab[i + 1];
        bTab[i + 1] = bTemp;
      }
    }
  }
  if ((iFilterLen & 1) > 0) {
    bTemp = bTab[(iFilterLen - 1) / 2];
  } else {
    bTemp = (bTab[iFilterLen / 2] + bTab[iFilterLen / 2 - 1]) / 2;
  }
  return bTemp;
}

void setup() {
  Serial.begin(115200);
  pinMode(TdsSensorPin, INPUT);
  pinMode(TurbiditySensorPin, INPUT);

  // Initialize LCD and sensors
  lcd.begin();
  lcd.backlight();
  lcd.clear();
  sensors.begin();

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print("Wifi Connecting");


  // Connect to WiFi and Blynk
  Blynk.begin(auth, ssid, pass);

  lcd.clear();
  lcd.setCursor(0, 0);

  lcd.print("Wifi Connected");

  delay(2000);
  
  lcd.clear();

}

void loop() {
  Blynk.run();

  // Request temperatures from DS18B20 sensors
  sensors.requestTemperatures();
  temp1 = sensors.getTempCByIndex(0);
  temp2 = sensors.getTempCByIndex(1);
  temp3 = sensors.getTempCByIndex(2);

  // Read water level percentages
  level1 = map(analogRead(WATER_SENSOR_1), 4095, 0, 0, 100);
  level2 = map(analogRead(WATER_SENSOR_2), 4095, 0, 0, 100);
  level3 = map(analogRead(WATER_SENSOR_3), 4095, 0, 0, 100);

  // Read TDS value
  static unsigned long tdsSampleTimepoint = millis();
  if (millis() - tdsSampleTimepoint > 40U) {
    tdsSampleTimepoint = millis();
    analogBuffer[analogBufferIndex] = analogRead(TdsSensorPin);
    Serial.println(analogRead(TdsSensorPin));
    analogBufferIndex++;
    if (analogBufferIndex == SCOUNT) {
      analogBufferIndex = 0;
    }
  }
  if (analogBufferIndex == 0) {
    for (int i = 0; i < SCOUNT; i++) {
      analogBufferTemp[i] = analogBuffer[i];
    }
    float averageVoltage = getMedianNum(analogBufferTemp, SCOUNT) * (float)VREF / 4096.0;
    float compensationCoefficient = 1.0 + 0.02 * (temperature - 25.0);
    float compensationVoltage = averageVoltage / compensationCoefficient;
    tdsValue = (133.42 * compensationVoltage * compensationVoltage * compensationVoltage - 255.86 * compensationVoltage * compensationVoltage + 857.39 * compensationVoltage) * 0.5;
  }

  // Read Turbidity value
  turbidityValue = map(analogRead(TurbiditySensorPin), 0, 2800, 10, 1);  // Example scaling
  turbidityValue = turbidityValue / 10;
  turbidityValue = constrain(turbidityValue, 0.1, 1);

  // Display values on LCD
  DisplayValues();

  // Send data to Blynk every 2 seconds
  if ((millis() - lastTime) >= 5000) {
    // Send water level data to Blynk
    Blynk.virtualWrite(V0, level1);
    Blynk.virtualWrite(V1, level2);
    Blynk.virtualWrite(V2, level3);
    // Send temperature data to Blynk
    Blynk.virtualWrite(V3, temp1);
    Blynk.virtualWrite(V4, temp2);
    lastTime = millis();
  } else {
  }
}

void DisplayValues() {
  lcd.setCursor(0, 0);
  lcd.print("T1:");
  lcd.print(temp1, 0);
  lcd.print("C W1:");
  lcd.print(level1);
  lcd.print("%  ");

  lcd.setCursor(0, 1);
  lcd.print("T2:");
  lcd.print(temp2, 0);
  lcd.print("C W2:");
  lcd.print(level2);
  lcd.print("%  ");

  lcd.setCursor(0, 2);
  lcd.print("T3:");
  lcd.print(temp3, 0);
  lcd.print("C W3:");
  lcd.print(level3);
  lcd.print("%  ");

  lcd.setCursor(0, 3);
  lcd.print("TDS:");
  lcd.print(tdsValue,0);
  lcd.print("ppm Turb:");
  lcd.print(turbidityValue,1);
  lcd.print("%  ");
}
