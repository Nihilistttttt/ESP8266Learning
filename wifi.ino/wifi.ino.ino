#include <ESP8266WiFi.h>
const char *WIFI_SSID = "山里灵活";
const char *WIFI_PASSWORD = "12345678";
int led = 2;  // 连接指示灯

void setup() {
  pinMode(led, OUTPUT);
  digitalWrite(led, 0);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  gotoWiFi();
}

void loop() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
    gotoWiFi();
  }
}
void gotoWiFi() {
  while (WiFi.status() != WL_CONNECTED) {
    bool is = digitalRead(led);
    digitalWrite(led, ~is);
    delay(500);
  }
  digitalWrite(led, 0);
}
