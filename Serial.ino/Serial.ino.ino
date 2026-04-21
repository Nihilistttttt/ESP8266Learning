#include <EEPROM.h>

// 保存字符串（不包含结尾 '\0'）
void saveString(int addr, const char* str) {
    int len = strlen(str);
    // 存储长度（小端模式）
    EEPROM.write(addr,     len & 0xFF);
    EEPROM.write(addr + 1, (len >> 8) & 0xFF);
    // 存储每个字符
    for (int i = 0; i < len; i++) {
        EEPROM.write(addr + 2 + i, str[i]);
    }
    EEPROM.commit();
}

// 读取字符串，返回 String 对象
String loadString(int addr) {
    int len = EEPROM.read(addr) | (EEPROM.read(addr + 1) << 8);
    if (len == 0 || len > 512) return String();  // 安全限制
    char buffer[len + 1];
    for (int i = 0; i < len; i++) {
        buffer[i] = EEPROM.read(addr + 2 + i);
    }
    buffer[len] = '\0';
    return String(buffer);
}

void setup() {
    Serial.begin(115200);
    EEPROM.begin(512);  // 分配 512 字节模拟 EEPROM

    // 写入示例
    saveString(0, "Hello ESP8266！");
    Serial.println("字符串已保存");

    // 读取示例
    String s = loadString(0);
    Serial.print("读取到的字符串：");
    Serial.println(s);
}

void loop() {}