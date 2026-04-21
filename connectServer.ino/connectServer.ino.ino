#include <ESP8266WiFi.h>
#include <WiFiClient.h>
const char *WiFi_ssid = "山里灵活";
const char *WiFi_password = "12345678";
const char *host = "106.13.4.20";
const int httpPort = 8888;
WiFiClient client;
bool is = 0;
int led = 2;
void gotoWiFi();
void connectServer();
void maintainConnection();
String Read_Tcp();
void TCP_Handler(String data);
void setup() {
  Serial.begin(115200);
  Serial.println("");
  pinMode(led, OUTPUT);
  digitalWrite(led, 0);
  WiFi.mode(WIFI_STA);                   // 配置STA模式
  WiFi.begin(WiFi_ssid, WiFi_password);  // 配置连接信息，开始连接
  gotoWiFi();
  Serial.print("路由器连接成功\n");
    connectServer();

  IPAddress softLocal(192, 168, 4, 1);    // IP地址
  IPAddress softGateway(192, 168, 1, 1);  // IP网关
  IPAddress softSubnet(255, 255, 255, 0);

  WiFi.softAPConfig(softLocal, softGateway, softSubnet);
  IPAddress myIP = WiFi.softAPIP();
  Serial.println(myIP);
}

void loop() {
}
void maintainConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    WiFi.begin(WiFi_ssid, WiFi_password);  // 配置连接信息，开始连接
    gotoWiFi();
  }else{
    if(!client.connected()){
      connectServer();
      return;
    }else{
      if(is == 0){
        client.print("hello,server");
      }
    }
  }
  TCP_Handler(Read_Tcp());
}
String Read_Tcp(){
  String data = "";
  while(client.available() > 0){
    data += char(client.read());
    delay(2);
  }
  return data;
}
void TCP_Handler(String data){
  if(data != ""){
    Serial.println("接受到服务器信息：\n");
    Serial.println(data);
    if(data == "open"){
      digitalWrite(led,0);
      client.print("open led");
    }else if(data == "close"){
      digitalWrite(led,1);
      client.print("close led");
    }
  }
}
void gotoWiFi() {
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
}
void connectServer() {
  Serial.print("开始连接服务器\n");
  client.connect(host, httpPort);
  delay(1000);
}
