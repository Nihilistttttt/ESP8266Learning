#ifndef NETWORK_H
#define NETWORK_H

#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

// 外部变量声明（在 network.cpp 中定义）
extern WiFiUDP Udp;
extern char readData[512];

// 配置 WiFi（在 main.ino 中提供 ssid/password，或者在这里定义常量）
void setupWiFi(const char* ssid, const char* password);
void maintainWiFiConnection(const char* ssid, const char* password);

// UDP 相关
void startUDP(unsigned int localPort);
String readUDP();
void sendUDP(String data, bool toRemote = true, IPAddress remoteIP = IPAddress(), unsigned int remotePort = 0);

// 处理接收到的数据（回调，可在 main.ino 中实现具体逻辑）
typedef void (*UDPHandlerCallback)(String data);
void setUDPHandler(UDPHandlerCallback callback);

#endif