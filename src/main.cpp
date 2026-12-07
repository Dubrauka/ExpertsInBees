#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "secrets-onrender.h"

String jsonBody = "{\"packet_id\":230, \"hive_node_id\":\"Hive-12\", \"measured_at\":\"2026-12-02 11:07:05\", \"received_at\":\"2026-12-02 11:07:05\", \"hub_id\":\"Gate-01\"}";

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
  NetworkClient client;

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  if (!client.connect(HOST_NAME, HTTP_PORT)) {
    Serial.println("DEBUG: Connection could not be established at this moment.");
  }
  
  else {
    String outputAsString = "";
    Serial.println("DEBUG: Connection established.");
    client.println(String(HTTP_METHOD) + " " + PATH_NAME + " HTTP/1.1");
    client.println("Host: " + String(HOST_NAME));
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
