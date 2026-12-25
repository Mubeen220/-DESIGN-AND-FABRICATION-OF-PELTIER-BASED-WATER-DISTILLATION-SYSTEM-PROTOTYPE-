// =====================================================================
//  Peltier-Based Water Distillation System - ESP32 IoT Bridge
//  Receives sensor packets from the Arduino Mega over UART (Serial2)
//  and publishes them to Firebase Realtime Database. The Unity dashboard
//  and the Google Apps Script logger read from the same RTDB node.
//
//  Credentials live in secrets.h (git-ignored).
//  Copy secrets.example.h -> secrets.h and fill in your own values.
// =====================================================================

#include "secrets.h"   // USER_EMAIL, USER_PASSWORD, DATABASE_URL, API_KEY, WIFI_SSID, WIFI_PASSWORD

#include <WiFi.h>
#include <Firebase_ESP_Client.h>  // Install from Library Manager
#include <addons/TokenHelper.h>   // Only if you do email/password auth
#include "addons/RTDBHelper.h"

// Define Firebase objects
FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;
FirebaseJson json;

String WaterState = "";

String incoming = "";
struct {
  int dirtyWaterLevel, processingWaterLevel, cleanTankLevel;
  int peltierHotTemp, peltierColdTemp, processingTemp;
  int tdsValue, turbidityNTU, phValue;
} readings;

void setup() {
  Serial.begin(115200);
  Serial2.begin(115200);
  delay(100);

  initWiFi();
  // Firebase Setup
  config.api_key = API_KEY;
  config.database_url = DATABASE_URL;
  Firebase.reconnectWiFi(true);
  fbdo.setResponseSize(4096);

  config.token_status_callback = tokenStatusCallback;
  config.max_token_generation_retry = 5;

  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  Firebase.begin(&config, &auth);
}

void loop() {
  // Read full line from Serial2 (Arduino Mega)
  while (Serial2.available()) {
    char c = Serial2.read();
    incoming += c;
    if (c == '\n') {
      parseAndSend(incoming);

      Serial.print("incoming from Arduino:");
      Serial.println(incoming);
      incoming = "";
    }
  }
  // USB serial input, useful for bench testing without the Mega
  while (Serial.available()) {
    char c = Serial.read();
    incoming += c;
    if (c == '\n') {
      parseAndSend(incoming);
      Serial.println(incoming);
      incoming = "";
    }
  }
}

void parseAndSend(const String& line) {
  // Expect "<v1,v2,...,v9>\r\n" or "<v1,...,v9>\n"
  String l = line;
  l.trim();
  if (l.length() < 3 || l[0] != '<' || l[l.length() - 1] != '>') {
    Serial.println("Bad packet");
    return;
  }
  String payload = l.substring(1, l.length() - 1);
  int from = 0;
  for (int i = 0; i < 9; i++) {
    int comma = payload.indexOf(',', from);
    String tok = (i < 8) ? payload.substring(from, comma)
                         : payload.substring(from);
    from = comma + 1;
    int val = tok.toInt();
    switch (i) {
      case 0: readings.dirtyWaterLevel = val; break;
      case 1: readings.processingWaterLevel = val; break;
      case 2: readings.cleanTankLevel = val; break;
      case 3: readings.peltierHotTemp = val; break;
      case 4: readings.peltierColdTemp = val; break;
      case 5: readings.processingTemp = val; break;
      case 6: readings.tdsValue = val; break;
      case 7: readings.turbidityNTU = val; break;
      case 8: readings.phValue = val; break;
    }
  }

  if (readings.cleanTankLevel > 50) {
    WaterState = "Water Available";
  } else {
    WaterState = "Water Not Available";
  }

  // Build a JSON object for a single write
  FirebaseJson json;

  json.set("0_WaterAlert", WaterState);
  json.set("1_dirtyWaterLevel", readings.dirtyWaterLevel);
  json.set("2_processingWaterLevel", readings.processingWaterLevel);
  json.set("3_cleanTankLevel", readings.cleanTankLevel);
  json.set("4_peltierHotTemp", readings.peltierHotTemp);
  json.set("5_peltierColdTemp", readings.peltierColdTemp);
  json.set("6_processingTemp", readings.processingTemp);
  json.set("7_tdsValue", readings.tdsValue);
  json.set("8_turbidityNTU", readings.turbidityNTU);
  json.set("9_phValue", readings.phValue);

  // Latest snapshot is overwritten at this path (history is kept by the Google Sheets logger)
  String path = "/sensorReadings";

  if (Firebase.RTDB.setJSON(&fbdo, path, &json)) {
    Serial.println("Data pushed");
  } else {
    Serial.printf("Failed: %s\n", fbdo.errorReason().c_str());
  }
}

// Initialize WiFi
void initWiFi() {
  Serial.println("Initializing WiFi ..");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  Serial.print("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(500);
  }
  Serial.println("Wifi Connected");
  delay(1000);
}
