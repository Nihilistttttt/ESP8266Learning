#include "udp_comm.h"
#include "config.h"
#include "display.h"
#include <ESP8266WiFi.h>
#include "message.h"
#include "ui.h"
#include "time_manager.h"
WiFiUDP messageUdp;
char readData[512];

// 外部声明 connectToWiFi（在 main.ino 中实现）
extern void connectToWiFi();
char udpMessage[500];
FrameState frameState_ = WAIT_HEADER;
char PayloadData_[512];
uint16_t PayloadLen_ = 0;
void Write_(String time, String content, bool single);
void maintainConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    connectToWiFi();
  } else {
    Udp_Handler(Read_Udp());
  }
  if (Serial.isRxEnabled()) {
    char Byte_ = Serial.read();
    switch (frameState_) {
      case WAIT_HEADER:
        {
          if (Byte_ == FRAME_HEAD) {
            frameState_ = IN_PAYLOAD;
          }
          break;
        }
      case IN_PAYLOAD:
        {
          if (Byte_ == FRAME_TAIL1) {
            frameState_ = WAIT_CR;
            break;
          }
          PayloadData_[PayloadLen_++] = Byte_;
          break;
        }
      case WAIT_CR:
        {
          if (Byte_ == FRAME_TAIL2) {
            char timeBuf[10];
            formatTime(timeBuf);
            messageUdp.beginPacket("", send_Port);
            Write_(timeBuf, PayloadData_, 1);
            messageUdp.endPacket();
            Serial.println("666");
            Serial.println(PayloadData_);
          }
          frameState_ = WAIT_HEADER;
          break;
        }
    }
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
  snprintf(udpMessage, sizeof(udpMessage), "%c%c%s%c%c", FRAME_HEAD, CMD_MSG, data.c_str(), FRAME_TAIL1, FRAME_TAIL2);
  Serial.println(udpMessage);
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
char TxBuf[64] = { 0 };

void Write_(String time, String content, bool single) {
  if (single) {
    messageUdp.beginPacket(messageUdp.remoteIP(), messageUdp.remotePort());
  } else {
    messageUdp.beginPacket("", send_Port);
  }
  // snprintf(TxBuf, sizeof(udpMessage), "%c%c%s%c%c", FRAME_HEAD, CMD_MSG, timeBuf, (content + '\0').c_str(), FRAME_TAIL1, FRAME_TAIL2);
  messageUdp.print(content);
  Serial.print(content);
  messageUdp.endPacket();
}
void Write_Udp(String time, String content, bool single) {
  uint32_t timestamp = formatTimeStamp();  // 获取当前 Unix 时间戳
  char timeBuf[5];
  timeBuf[0] = (timestamp >> 24) & 0xFF;
  timeBuf[1] = (timestamp >> 16) & 0xFF;
  timeBuf[2] = (timestamp >> 8) & 0xFF;
  timeBuf[3] = timestamp & 0xFF;
  timeBuf[4] = '|';
  if (single) {
    messageUdp.beginPacket(messageUdp.remoteIP(), messageUdp.remotePort());
  } else {
    messageUdp.beginPacket("", send_Port);
  }
  snprintf(TxBuf, sizeof(udpMessage), "%c%c%s%c%c", FRAME_HEAD, CMD_MSG, timeBuf, (content + '\0').c_str(), FRAME_TAIL1, FRAME_TAIL2);
  messageUdp.print(timeBuf + content);
  Serial.print(TxBuf);
  saveMessage(time, content, true);
  hasMessage = true;
  messageUdp.endPacket();
}