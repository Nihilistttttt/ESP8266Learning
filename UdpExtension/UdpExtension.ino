#include "oled_driver.h"
#include "network.h"
#include "oledfont.h"   // 字库

// WiFi 配置
const char* WIFI_SSID = "山里灵活";
const char* WIFI_PASSWORD = "12345678";

// UDP 端口
const unsigned int UDP_READ_PORT = 41001;
const unsigned int UDP_SEND_PORT = 41002;

int led = 2;  // GPIO2

// UDP 数据回调函数
void onUDPReceived(String data) {
    Serial.println("Received: " + data);
    OLED_ShowString(0, 0, data.c_str(), 16);

    if (data == "open") {
        digitalWrite(led, LOW);
        sendUDP("open led", true);
    } else if (data == "close") {
        digitalWrite(led, HIGH);
        sendUDP("close led", true);
    } else if (data == "request") {
        digitalWrite(led, HIGH);
        sendUDP("get", true);
    }
}

void setup() {
    Serial.begin(115200);

    // 初始化 LED
    pinMode(led, OUTPUT);
    digitalWrite(led, HIGH);

    // 初始化 SPI（用于 OLED）
    SPI.begin();
    SPI.setBitOrder(MSBFIRST);
    SPI.setDataMode(SPI_MODE0);
    SPI.setClockDivider(SPI_CLOCK_DIV4);

    // 初始化 OLED
    OLED_Init();
    OLED_Clear();
    OLED_ShowString(0, 0, "Connecting WiFi", 16);

    // 连接 WiFi
    setupWiFi(WIFI_SSID, WIFI_PASSWORD);
    OLED_ShowString(0, 2, "WiFi OK", 16);

    // 启动 UDP
    startUDP(UDP_READ_PORT);
    OLED_ShowString(0, 4, "UDP Ready", 16);
    setUDPHandler(onUDPReceived);

    delay(2000);
    OLED_Clear();
}

void loop() {
    // 维护 WiFi 连接
    maintainWiFiConnection(WIFI_SSID, WIFI_PASSWORD);
    // 处理 UDP 消息（非阻塞）
    processUDP();
    delay(10);  // 适当延时，避免 CPU 过载
}