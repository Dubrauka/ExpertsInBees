#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
const char *ssid = "BOW 5102";
const char *password = "2}100jE9";

int HTTP_PORT = 5000;
String HTTP_METHOD = "GET";
char HOST_NAME[] = "192.168.137.1";
String PATH_NAME = "/api/hives";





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
    client.println(HTTP_METHOD + " " + PATH_NAME + " HTTP/1.1");
    client.println("Host: " + String(HOST_NAME));
    client.println("Connection: close");
    client.println(); // end HTTP header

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
