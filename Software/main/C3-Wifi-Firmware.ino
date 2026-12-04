#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>

const char *ssid = "BOW 5102";
const char *password = "2}100jE9";

int HTTP_PORT = 443;
String HTTP_METHOD = "GET";
char HOST_NAME[] = "catfact.ninja";
String PATH_NAME = "/fact";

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
  Serial.println(HOST_NAME);
  Serial.println(HTTP_PORT);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  client.setInsecure();

  if (!client.connect(HOST_NAME, HTTP_PORT)) {
    Serial.println("DEBUG: Connection could not be established at this moment.");
  }
  
  else {
    Serial.println("DEBUG: Connection established.");
    client.println(HTTP_METHOD + " " + PATH_NAME + " HTTP/1.1");
    client.println("Host: " + String(HOST_NAME));
    client.println("Connection: close");
    client.println(); // end HTTP header

    while (client.connected() || client.available()) {
      if (client.available()) {
        char c = client.read();
        Serial.print(c);
      }
    }
    Serial.println("Connection disconnected");
  }
}


void setup() {
  Serial.begin(115200);

  // We start by connecting to a WiFi network
  establishWiFiConnect();

  sendServerRequest();
}

void loop() {
  Serial.print(".");
  delay(1000);
}
