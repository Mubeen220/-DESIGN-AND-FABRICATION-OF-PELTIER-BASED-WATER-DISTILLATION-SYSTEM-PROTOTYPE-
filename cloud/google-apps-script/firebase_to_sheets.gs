/**
 * Firebase RTDB -> Google Sheets logger
 *
 * Fetches the latest sensor snapshot written by the ESP32 bridge
 * (node: /sensorReadings) and appends it to a Google Sheet with a timestamp,
 * building a time-series dataset for later analysis.
 *
 * Setup:
 *   1. Open a Google Sheet -> Extensions -> Apps Script, paste this file.
 *   2. Set RTDB_URL below to your own database (keep the trailing .json).
 *      If your database rules require auth, append "?auth=<token>" or use
 *      a service account; do not commit real tokens.
 *   3. Run fetchAndStoreWaterData() once to authorise, then add a
 *      time-driven trigger (e.g. every minute) via Triggers -> Add Trigger.
 */
var RTDB_URL = "https://<your-project-id>-default-rtdb.<region>.firebasedatabase.app/sensorReadings.json";

function fetchAndStoreWaterData() {
  var ss    = SpreadsheetApp.getActiveSpreadsheet();
  var sheet = ss.getSheetByName("FirebaseRtdbDataSheet");
  if (!sheet) {
    sheet = ss.insertSheet("FirebaseRtdbDataSheet");
    // add header row
    sheet.appendRow([
      "Timestamp",
      "WaterAlert",
      "DirtyWaterLevel",
      "ProcessingWaterLevel",
      "CleanTankLevel",
      "PeltierHotTemp",
      "PeltierColdTemp",
      "ProcessingTemp",
      "TDSValue",
      "TurbidityNTU",
      "pHValue"
    ]);
  }

  var options = {
    "method"            : "get",
    "muteHttpExceptions": true
  };

  var response = UrlFetchApp.fetch(RTDB_URL, options);
  if (response.getResponseCode() !== 200) {
    Logger.log("Failed to fetch data. HTTP code: " + response.getResponseCode());
    return;
  }

  var json = JSON.parse(response.getContentText());
  if (!json) {
    Logger.log("No JSON payload returned.");
    return;
  }

  // Format timestamp in the spreadsheet's timezone
  var tz        = Session.getScriptTimeZone();
  var timestamp = Utilities.formatDate(new Date(), tz, "yyyy-MM-dd HH:mm:ss");

  // Build the row based on the JSON structure written by the ESP32
  var rowData = [
    timestamp,
    json["0_WaterAlert"] || "",
    json["1_dirtyWaterLevel"],
    json["2_processingWaterLevel"],
    json["3_cleanTankLevel"],
    json["4_peltierHotTemp"],
    json["5_peltierColdTemp"],
    json["6_processingTemp"],
    json["7_tdsValue"],
    json["8_turbidityNTU"],
    json["9_phValue"]
  ];

  sheet.appendRow(rowData);
}
