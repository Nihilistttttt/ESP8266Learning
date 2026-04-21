#include <ESP8266WiFi.h>
const char *hotspot_ssid = "sb刘**";
const char *hotspot_password = "12345678";
int led = 2;
void setup() {
  Serial.begin(115200);
  Serial.println("");
  pinMode(led, OUTPUT);
  digitalWrite(led, 0);
  WiFi.mode(WIFI_AP);  // 配置AP模式
  WiFi.softAP(hotspot_ssid, hotspot_password);

  IPAddress softLocal(192, 168, 4, 1);    // IP地址
  IPAddress softGateway(192, 168, 1, 1);  // IP网关
  IPAddress softSubnet(255, 255, 255, 0);

  WiFi.softAPConfig(softLocal, softGateway, softSubnet);
  IPAddress myIP = WiFi.softAPIP();
  Serial.println(myIP);
}

void loop() {
  int gotoAP = WiFi.softAPgetStationNum();  // 获取当前连接到AP的设备数量
  if (gotoAP == 0) {
    digitalWrite(led, 1);
  } else {
    digitalWrite(led, 0);
  }
}
