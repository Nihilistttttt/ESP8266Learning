#include "udp_comm.h"
#include "config.h"
#include "display.h"
#include <ESP8266WiFi.h>
#include "message.h"
#include "ui.h"
WiFiUDP messageUdp;
char readData[512];

// 外部声明 connectToWiFi（在 main.ino 中实现）
extern void connectToWiFi();

void maintainConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    connectToWiFi();
  } else {
    Udp_Handler(Read_Udp());
  }
}
void maintainConnectionWithoutDisconnect() {
  if (WiFi.status() == WL_CONNECTED) Udp_Handler(Read_Udp());
}
String Read_Udp() {
  String data = "";
  int packetSize = messageUdp.parsePacket();
  if (packetSize) {
    Serial.printf("Received UDP packet, size=%d\n", packetSize);
    memset(readData, 0x00, sizeof(readData));
    messageUdp.read(readData, 511);
    messageUdp.flush();
    data.reserve(packetSize + 1);
    for (int i = 0; i < packetSize; i++) {
      data += readData[i];
    }
  }
  return data;
}

void Udp_Handler(String data) {
  if (data == "") return;

  Serial.println("接受到信息：\n");
  Serial.println(data);
  if (page == PAGE_BB_MESSAGE) {
    OLED_Clear();
  }

  int separator = data.indexOf('|');

  String time = "";
  String message = "";
  if (separator != -1) {
    time = data.substring(0, separator);
    message = data.substring(separator + 1);
    saveMessage(time, message, false);
  } else {
    saveMessage("", message, false);
    message = data;
  }
  hasMessage = true;
  BBNotice();
}

void Write_Udp(String time, String content, bool single) {
  if (single) {
    messageUdp.beginPacket(messageUdp.remoteIP(), messageUdp.remotePort());
  } else {
    messageUdp.beginPacket("", send_Port);
  }
  messageUdp.print(time + "|" + content);
  saveMessage(time, content, true);
  hasMessage = true;
  messageUdp.endPacket();
}