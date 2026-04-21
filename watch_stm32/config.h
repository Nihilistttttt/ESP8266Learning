#ifndef CONFIG_H
#define CONFIG_H
// 帧定界符
#define FRAME_HEAD  0xAA
#define FRAME_TAIL1 0x0D   // '\r'
#define FRAME_TAIL2 0x0A   // '\n'

// 命令类型
typedef enum {
    CMD_TIME = 0x01,
    CMD_MSG  = 0x02,
    CMD_CMD  = 0x03,
    CMD_NULL = 0x04
} CmdType;
typedef enum {
  WAIT_HEADER,
  IN_PAYLOAD,
  WAIT_CR
} FrameState;
// ==================== WiFi 配置 ====================
extern const char* WIFI_SSID;
extern const char* WIFI_PASSWORD;

// ==================== NTP 配置 ====================
extern const long TIMEZONE_OFFSET;      // 东八区 8*3600
extern const char* NTP_SERVER;
extern const unsigned long SYNC_INTERVAL; // 24小时同步一次
// ==================== UDP 端口 ====================
extern unsigned int read_Port;   // 监听端口
extern unsigned int send_Port;   // 发送端口

// ==================== 按键引脚定义 ====================
#define selectButton 2  // D4
#define confirmButton 5  // D1

// ==================== 蜂鸣器引脚 ====================
#define buzzer 16  // D0

// ==================== OLED 引脚定义 (SPI) ====================
#define scl 14  // D5
#define sda 13  // D7
#define res 4   // D2
#define dc 0    // D3
#define cs 15   // D8

// ==================== OLED 命令/数据 ====================
#define OLED_CMD 0
#define OLED_DATA 1

// ==================== OLED 端口操作宏 ====================
#define OLED_SCL_Clr() digitalWrite(scl, LOW)
#define OLED_SCL_Set() digitalWrite(scl, HIGH)
#define OLED_SDA_Clr() digitalWrite(sda, LOW)
#define OLED_SDA_Set() digitalWrite(sda, HIGH)
#define OLED_RES_Clr() digitalWrite(res, LOW)
#define OLED_RES_Set() digitalWrite(res, HIGH)
#define OLED_DC_Clr() digitalWrite(dc, LOW)
#define OLED_DC_Set() digitalWrite(dc, HIGH)
#define OLED_CS_Clr() digitalWrite(cs, LOW)
#define OLED_CS_Set() digitalWrite(cs, HIGH)

#endif