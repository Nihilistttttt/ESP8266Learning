#ifndef UDP_COMM_H
#define UDP_COMM_H

#include <Arduino.h>
#include <WiFiUdp.h>

extern WiFiUDP messageUdp;      // UDP 对象
extern char readData[512];
extern void BBNotice();
void maintainConnection();      // 保持WiFi连接并处理UDP数据
void maintainConnectionWithoutDisconnect();
String Read_Udp();              // 读取UDP数据包
void Udp_Handler(String data);  // 处理接收到的消息
void Write_Udp(String time, String data, bool single);  // 发送UDP消息

#endif