#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "secrets-onrender.h"

String jsonBody = R"json({
  "packet_id": 1,
  "hive_node_id": "Hive-01",
  "hub_id": "Gate-01",
  "measured_at": "2026-12-07T09:19:04Z",
  "readings": [
    {"sensor_id": "temp", "value": 11.5, "status": "ok"},
    {"sensor_id": "rh", "value": 11.0, "status": "ok"},
    {"sensor_id": "co2", "value": 1111, "status": "ok"},
    {"sensor_id": "weight", "value": 11.42, "status": "ok"},
    {"sensor_id": "airflow", "value": 11.12, "status": "ok"},
    {"sensor_id": "accel_x", "value": 11.002, "status": "ok"},
    {"sensor_id": "accel_y", "value": -11.001, "status": "ok"},
    {"sensor_id": "accel_z", "value": 11.003, "status": "ok"},
    {"sensor_id": "battery", "value": 1.05, "status": "ok"},
    {"sensor_id": "battery_pct", "value": 11.5, "status": "ok"},
    {"sensor_id": "battery_drain", "value": 11.04, "status": "ok"}
  ]
})json";

void establishWiFiConnect() {
  Serial.println();
  Serial.println("******************************************************");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());
}




void sendServerRequest() {
  WiFiClientSecure client;

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  client.setInsecure(); // Disable SSL certificate verification

  if (!client.connect(HOST_NAME, HTTP_PORT)) {
    Serial.println("DEBUG: Connection could not be established at this moment.");
  }
  
  else {
    String outputAsString = "";
    Serial.println("DEBUG: Connection established.");
    client.println(String(HTTP_METHOD) + " " + PATH_NAME + " HTTP/1.1");
    client.println("Host: " + String(HOST_NAME));
    client.println("Authorization: Bearer " + String(ACCESS_TOKEN));
    client.println("Connection: close");
    client.println("Content-Type: application/json");
    client.print("Content-Length: ");
    client.println(jsonBody.length());
    client.println(); // end HTTP headers
    client.print(jsonBody); // send the JSON body

    while (client.connected() || client.available()) {
      if (client.available()) {
        char c = client.read();
        outputAsString += c;
      }
    }
    Serial.println("Connection disconnected");
    Serial.println(outputAsString);
  }
}




void setup() {
  Serial.begin(115200);

  // We start by connecting to a WiFi network
  establishWiFiConnect();

  sendServerRequest();
}




void loop() {
}
