#include "network.h"

WiFiUDP Udp;
char readData[512];
static UDPHandlerCallback udpCallback = nullptr;

void setupWiFi(const char* ssid, const char* password) {
    WiFi.mode(WIFI_STA);
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(500);
        Serial.print(".");
    }
    Serial.println("\nWiFi connected");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
}

void maintainWiFiConnection(const char* ssid, const char* password) {
    if (WiFi.status() != WL_CONNECTED) {
        WiFi.disconnect();
        WiFi.begin(ssid, password);
        while (WiFi.status() != WL_CONNECTED) {
            delay(500);
            Serial.print(".");
        }
        Serial.println("\nWiFi reconnected");
    }
}

void startUDP(unsigned int localPort) {
    Udp.begin(localPort);
    Serial.printf("UDP listening on port %d\n", localPort);
}

String readUDP() {
    String data = "";
    int packetSize = Udp.parsePacket();
    if (packetSize) {
        memset(readData, 0x00, sizeof(readData));
        Udp.read(readData, sizeof(readData) - 1);
        Udp.flush();
        data = String(readData);
    }
    return data;
}

void sendUDP(String data, bool toRemote, IPAddress remoteIP, unsigned int remotePort) {
    if (toRemote) {
        if (Udp.remoteIP() && Udp.remotePort()) {
            Udp.beginPacket(Udp.remoteIP(), Udp.remotePort());
        } else {
            return; // 没有有效的远程地址
        }
    } else {
        if (remoteIP && remotePort) {
            Udp.beginPacket(remoteIP, remotePort);
        } else {
            return;
        }
    }
    Udp.print(data);
    Udp.endPacket();
}

void setUDPHandler(UDPHandlerCallback callback) {
    udpCallback = callback;
}

// 建议在 main.ino 的 loop 中调用一个处理函数，而不是在这里阻塞
void processUDP() {
    String data = readUDP();
    if (data != "" && udpCallback != nullptr) {
        udpCallback(data);
    }
}