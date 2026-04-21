#include <SPI.h>
#include "oledfont.h"
#include <string.h>
#include <ESP8266WiFi.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <time.h>  // 用于时间转换（localtime）
#include <Ticker.h>

// ==================== WiFi 配置 ====================
const char* WIFI_SSID = "山里灵活";
const char* WIFI_PASSWORD = "12345678";

// ==================== NTP 配置 ====================
const long TIMEZONE_OFFSET = 8 * 3600;  // 东八区
const char* NTP_SERVER = "ntp.aliyun.com";
const unsigned long SYNC_INTERVAL = 86400000;  // 24小时同步一次

unsigned int read_Port = 41001;  // 监听端口
unsigned int send_Port = 41002;  // 发送端口
char readData[512];              //数据缓存
WiFiUDP timeUdp;                 // 定义UDP对象
WiFiUDP messageUdp;              // 定义UDP对象

NTPClient timeClient(timeUdp, NTP_SERVER, TIMEZONE_OFFSET, SYNC_INTERVAL);

// ==================== 本地时间变量 ====================
volatile uint16_t year = 2025;
volatile uint8_t month = 1;
volatile uint8_t day = 1;
volatile uint8_t hour = 0;
volatile uint8_t minute = 0;
volatile uint8_t second = 0;
volatile uint8_t weekday = 0;
volatile bool needUpdateTime = false;
volatile bool timeChanged = false;
const char* weekday_abbr[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
// ==================== 闹钟时间变量 ====================
volatile uint8_t alarmHour = 0;
volatile uint8_t alarmMinute = 0;
volatile bool alarmSet = false;
volatile bool alarmRinging = false;
// ==================== 蜂鸣器翻转 ====================
volatile uint8_t buzzerFlip = 0;
// ==================== 页面状态枚举 ====================
enum PageState {
  PAGE_TIME,
  PAGE_ALARM,
  PAGE_BB_MESSAGE,
  PAGE_BB_OPTION,
  PAGE_BB_SEND_MESSAGE
};
// ==================== 闹钟页面状态枚举 ====================
enum AlarmOption {
  HOUR_ADD,
  MINUTE_ADD,
  ALARM_CONFIRM,
  ALARM_CANCEL,
  ALARM_BACK
};
// ==================== BB机页面状态枚举 ====================
enum BBOption {
  SEND_MESSAGE,
  PREVIOUS_MESSAGE,
  NEXT_MESSAGE,
  BB_BACK,
  BB_HOME
};
enum BBSendMessageOption {
  HELLO_WORLD,
  I_LOVE_YOU,
  GOODBYE,
  HELLO_ESP8266,
  BB_MESSAGE_BACK
};
// ==================== 按键标志变量  ====================
volatile bool alarmRequest = false;
volatile bool bbRequest = false;
PageState page = PAGE_TIME;
AlarmOption alarmOption = ALARM_BACK;
bool optionConfirm = false;
BBOption bbOption = BB_BACK;
BBSendMessageOption bbSendMessageOption = BB_MESSAGE_BACK;
// ==================== 按键次数变量  ====================
int push_count = 0;
// ==================== 定时器变量  ====================
Ticker timer1;
// ==================== 按键 引脚定义 ====================
#define button1 2  // D4
#define button2 5  // D1
// ==================== 蜂鸣器 引脚定义 ====================
#define buzzer 16  // D0
// ==================== LED 引脚定义 ====================
// #define led 16  // D0
// ==================== OLED 引脚定义 ====================
#define scl 14  // D5
#define sda 13  // D7
#define res 4   // D2
#define dc 0    // D3
#define cs 15   // D8

#define OLED_CMD 0
#define OLED_DATA 1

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

// ==================== 函数声明 ====================
void OLED_WR_Byte(uint8_t dat, uint8_t cmd);
void OLED_Set_Pos(uint8_t x, uint8_t y);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ClearLastTwoLines(void);
void OLED_ClearFirstTwoLines(void);
void OLED_ShowString(uint8_t x, uint8_t y, const char* chr, uint8_t sizey);
void OLED_ShowChar(uint8_t x, uint8_t y, const uint8_t chr, uint8_t sizey);
void connectToWiFi();
void syncFromNTP();               // 从NTP获取完整时间并更新本地变量
void updateDateTime();            // 本地时间增加1秒（处理年月日进位）
void formatDate(char* buf);       // 格式化日期 YYYY-MM-DD
void formatTime(char* buf);       // 格式化时间 HH:MM:SS
void formatAlarmTime(char* buf);  // 格式化闹钟时间 HH:MM
boolean isLeapYear(uint16_t y);   // 判断闰年
uint8_t daysInMonth(uint16_t y, uint8_t m);
void myPrint();
void maintainConnection();
String Read_Udp();
void Udp_Handler(String data);
void updateDateTimeDisplay(void);
void backToHomePage(void);  // 回到初始页面
void backToBBMessagePage(void);
// ==================== 中断函数 ====================
void ICACHE_RAM_ATTR isr1() {
  alarmRequest = true;
}
void ICACHE_RAM_ATTR isr2() {
  bbRequest = true;
}
// ==================== 定时器函数 ====================
void timer1_cb() {
  updateDateTime();
  timeChanged = true;
  buzzerFlip = ~buzzerFlip;
  if (alarmSet && (alarmHour == hour) && (alarmMinute == minute)) {
    alarmRinging = true;
  } else {
    alarmRinging = false;
  }
}
// ==================== setup ====================
void setup() {
  Serial.begin(115200);
  // pinMode(led, OUTPUT);            // 初始化LED引脚
  pinMode(buzzer, OUTPUT);         // 初始化蜂鸣器引脚
  pinMode(button1, INPUT_PULLUP);  // 初始化按键引脚
  pinMode(button2, INPUT_PULLUP);  // 初始化按键引脚
  // digitalWrite(led, 0);            // LED初始熄灭
  digitalWrite(buzzer, 1);      // 蜂鸣器初始响
  messageUdp.begin(read_Port);  // 设置监听端口

  // 初始化OLED引脚
  pinMode(scl, OUTPUT);
  pinMode(sda, OUTPUT);
  pinMode(res, OUTPUT);
  pinMode(dc, OUTPUT);
  pinMode(cs, OUTPUT);

  // 初始化SPI
  SPI.begin();
  SPI.setBitOrder(MSBFIRST);
  SPI.setDataMode(SPI_MODE0);
  SPI.setClockDivider(SPI_CLOCK_DIV4);

  // 初始化OLED
  OLED_Init();
  OLED_Clear();
  OLED_ShowString(0, 0, "Connecting WiFi.", 16);

  // 连接WiFi
  connectToWiFi();

  // 等待第一次时间同步
  // 初始化NTP客户端
  timeClient.begin();
  OLED_ShowString(0, 2, "Syncing Time...", 16);
  while (!timeClient.update()) {
    timeClient.forceUpdate();
    delay(500);
  }

  // 同步本地时间变量
  syncFromNTP();

  // 清屏准备显示
  OLED_Clear();

  attachInterrupt(digitalPinToInterrupt(button1), isr1, FALLING);
  attachInterrupt(digitalPinToInterrupt(button2), isr2, FALLING);
}

// ==================== loop ====================
unsigned long lastSyncTime = 0;  // 上次同步的毫秒数
bool firstRefresh = false;
void loop() {
  if (alarmRinging) {
    digitalWrite(buzzer, buzzerFlip);
  }  // 蜂鸣器响
  // 处理按键请求（带消抖）
  if (alarmRequest) {
    delay(50);
    if (digitalRead(button1) == LOW) {
      switch (page) {
        case PAGE_TIME:
          {
            page = PAGE_ALARM;
            // 进入闹钟界面时初始化闹钟显示时间
            if (alarmRinging) {
              alarmRinging = false;
              alarmSet = false;
              digitalWrite(buzzer, HIGH);
            }
            if (!alarmSet) {
              alarmHour = hour;
              alarmMinute = minute;
            }
            firstRefresh = true;
            break;
          }
        case PAGE_ALARM:
          {
            switch (push_count++ % 5) {
              case 0:
                {
                  alarmOption = HOUR_ADD;
                  break;
                }
              case 1:
                {
                  alarmOption = MINUTE_ADD;
                  break;
                }
              case 2:
                {
                  alarmOption = ALARM_CONFIRM;
                  break;
                }
              case 3:
                {
                  alarmOption = ALARM_CANCEL;
                  break;
                }
              case 4:
                {
                  alarmOption = ALARM_BACK;
                  break;
                }
            }
            break;
          }
        case PAGE_BB_MESSAGE:
          {
            page = PAGE_BB_OPTION;
            firstRefresh = true;
            break;
          }
        case PAGE_BB_OPTION:
          {
            switch (push_count++ % 5) {
              case 0:
                {
                  bbOption = BB_HOME;
                  break;
                }
              case 1:
                {
                  bbOption = SEND_MESSAGE;
                  break;
                }
              case 2:
                {
                  bbOption = PREVIOUS_MESSAGE;
                  break;
                }
              case 3:
                {
                  bbOption = NEXT_MESSAGE;
                  break;
                }
              case 4:
                {
                  bbOption = BB_BACK;
                  break;
                }
            }
            break;
          }
        case PAGE_BB_SEND_MESSAGE:
          {
            switch (push_count++ % 5) {
              case 0:
                {
                  bbSendMessageOption = HELLO_WORLD;
                  break;
                }
              case 1:
                {
                  bbSendMessageOption = I_LOVE_YOU;
                  break;
                }
              case 2:
                {
                  bbSendMessageOption = GOODBYE;
                  break;
                }
              case 3:
                {
                  bbSendMessageOption = HELLO_ESP8266;
                  break;
                }
              case 4:
                {
                  bbSendMessageOption = BB_MESSAGE_BACK;
                  break;
                }
            }
            break;
          }
      }
    }
    alarmRequest = false;
  }
  if (bbRequest) {
    delay(50);
    if (digitalRead(button2) == LOW) {
      switch (page) {
        case PAGE_TIME:
          {
            page = PAGE_BB_MESSAGE;
            firstRefresh = true;
            break;
          }
        case PAGE_ALARM:
          {
            optionConfirm = true;
            break;
          }
        case PAGE_BB_MESSAGE:
          {
            optionConfirm = true;
            break;
          }
        case PAGE_BB_OPTION:
          {
            optionConfirm = true;
            break;
          }
        case PAGE_BB_SEND_MESSAGE:
          {
            optionConfirm = true;
            break;
          }
      }
    }
    bbRequest = false;
  }
  switch (page) {
    case PAGE_TIME:
      {
        unsigned long now = millis();
        // 每24小时从NTP校准一次
        if (now - lastSyncTime >= SYNC_INTERVAL) {
          if (timeClient.update()) {
            syncFromNTP();
            Serial.println("NTP sync OK");
          } else {
            Serial.println("NTP sync failed, using local time");
          }
          lastSyncTime = now;
        }
        if (timeChanged) {
          timeChanged = false;
          updateDateTimeDisplay();
        }
        break;
      }
    case PAGE_ALARM:
      {
        char timeBuf[12];
        char option[12] = "   ";
        static char lastTimeBuf[12] = { 0 };
        static AlarmOption lastAlarmOption = ALARM_BACK;
        formatAlarmTime(timeBuf);
        bool needRefresh = (lastAlarmOption != alarmOption) || (strcmp(lastTimeBuf, timeBuf) != 0);
        if (needRefresh || firstRefresh) {
          firstRefresh = false;
          OLED_Clear();
          memcpy(lastTimeBuf, timeBuf, sizeof(lastTimeBuf));
          lastAlarmOption = alarmOption;
          OLED_ShowString(0, 0, timeBuf, 16);
          const char* preOption = "";
          const char* selOption = "";
          const char* posOption = "";
          switch (alarmOption) {
            case HOUR_ADD:
              {
                preOption = "      back      ";
                selOption = "->   hour++   <-";
                posOption = "    minute++    ";
                break;
              }
            case MINUTE_ADD:
              {
                preOption = "     hour++     ";
                selOption = "->  minute++  <-";
                posOption = "    confirm     ";
                break;
              }
            case ALARM_CONFIRM:
              {
                preOption = "    minute++    ";
                selOption = "->  confirm   <-";
                posOption = "     cancel     ";
                break;
              }
            case ALARM_CANCEL:
              {
                preOption = "    confirm     ";
                selOption = "->   cancel   <-";
                posOption = "      back      ";
                break;
              }
            case ALARM_BACK:
              {
                preOption = "     cancel     ";
                selOption = "->    back    <-";
                posOption = "     hour++     ";
                break;
              }
          }  // 菜单项
          OLED_ShowString(0, 2, preOption, 16);
          OLED_ShowString(0, 4, selOption, 16);
          OLED_ShowString(0, 6, posOption, 16);
        }
        if (optionConfirm) {
          optionConfirm = false;
          switch (alarmOption) {
            case HOUR_ADD:
              {
                if (++alarmHour > 23) alarmHour = 0;
                break;
              }  // 小时增加1
            case MINUTE_ADD:
              {
                if (++alarmMinute > 59) alarmMinute = 0;
                break;
              }  // 分钟增加1
            case ALARM_CONFIRM:
              {
                alarmSet = true;
                backToHomePage();
                break;
              }  // 设置闹钟并回到初始页面
            case ALARM_CANCEL:
              {
                alarmSet = false;
                backToHomePage();
                break;
              }  // 关闭闹钟并回到初始页面
            case ALARM_BACK:
              {
                backToHomePage();
                break;
              }  // 仅回到初始页面
          }      // 菜单项
        }
        break;
      }
    case PAGE_BB_MESSAGE:
      {
        if (firstRefresh) {
          firstRefresh = false;
          OLED_Clear();
          OLED_ShowString(0, 0, "BB Mode", 16);
          OLED_ShowString(0, 2, "Waiting for UDP.", 16);
        }
        maintainConnection();
        if (optionConfirm) {
          optionConfirm = false;
          backToHomePage();
        }
        break;
      }
    case PAGE_BB_OPTION:
      {
        static BBOption lastBBOption = SEND_MESSAGE;
        bool needRefresh = (lastBBOption != bbOption);
        if (needRefresh || firstRefresh) {
          lastBBOption = bbOption;  // 更新上次选项
          firstRefresh = false;     // 确保重置标志
          const char* preOption = "";
          const char* selOption = "";
          const char* posOption = "";
          switch (bbOption) {
            case SEND_MESSAGE:
              preOption = "      home      ";
              selOption = "->  send msg  <-";
              posOption = "    prev msg    ";
              break;
            case PREVIOUS_MESSAGE:
              preOption = "    send msg    ";
              selOption = "->  prev msg  <-";
              posOption = "    next msg    ";
              break;
            case NEXT_MESSAGE:
              preOption = "    prev msg    ";
              selOption = "->  next msg  <-";
              posOption = "      back      ";
              break;
            case BB_BACK:
              preOption = "    next msg    ";
              selOption = "->    back    <-";
              posOption = "      home      ";
              break;
            case BB_HOME:
              preOption = "      back      ";
              selOption = "->    home    <-";
              posOption = "    send msg    ";
              break;
          }  // 菜单项
          OLED_Clear();
          OLED_ShowString(0, 0, "want to select:", 16);
          OLED_ShowString(0, 2, preOption, 16);
          OLED_ShowString(0, 4, selOption, 16);
          OLED_ShowString(0, 6, posOption, 16);
        }
        if (optionConfirm) {
          optionConfirm = false;
          switch (bbOption) {
            case SEND_MESSAGE:
              page = PAGE_BB_SEND_MESSAGE;  // 进入BB机发送消息页面
              firstRefresh = true;
              push_count = 0;               // 重置进入界面时的初始选项
              break;
            case PREVIOUS_MESSAGE:

              break;
            case NEXT_MESSAGE:

              break;
            case BB_BACK:
              backToBBMessagePage();
              break;
            case BB_HOME:
              backToHomePage();
              break;
          }  // 菜单项具体功能
        }
        break;
      }
    case PAGE_BB_SEND_MESSAGE:
      {
        static BBSendMessageOption lastBBSendMessageOption = BB_MESSAGE_BACK;
        bool needRefresh = (lastBBSendMessageOption != bbSendMessageOption);
        if (needRefresh || firstRefresh) {
          lastBBSendMessageOption = bbSendMessageOption;  // 更新上次选项
          firstRefresh = false;                           // 确保重置标志
          const char* preOption = "";
          const char* selOption = "";
          const char* posOption = "";
          switch (bbSendMessageOption) {
            case HELLO_WORLD:
              preOption = "      back      ";
              selOption = "->hello world!<-";
              posOption = "   I love you   ";
              break;
            case I_LOVE_YOU:
              preOption = "  hello world!  ";
              selOption = "-> I love you <-";
              posOption = "    goodbye!    ";
              break;
            case GOODBYE:
              preOption = "   I love you   ";
              selOption = "->  goodbye!  <-";
              posOption = " hello esp8266! ";
              break;
            case HELLO_ESP8266:
              preOption = "    goodbye!    ";
              selOption = "-> hello esp! <-";
              posOption = "      back      ";
              break;
            case BB_MESSAGE_BACK:
              preOption = " hello esp8266! ";
              selOption = "->    back    <-";
              posOption = "  hello world!  ";
              break;
          }  // 菜单项
          OLED_Clear();
          OLED_ShowString(0, 0, "want to send:", 16);
          OLED_ShowString(0, 2, preOption, 16);
          OLED_ShowString(0, 4, selOption, 16);
          OLED_ShowString(0, 6, posOption, 16);
        }
        if (optionConfirm) {
          optionConfirm = false;
          switch (bbSendMessageOption) {
            case HELLO_WORLD:
              myPrint("hello world!", 1);
              backToBBMessagePage();
              break;
            case I_LOVE_YOU:
              myPrint("I love you", 1);
              backToBBMessagePage();
              break;
            case GOODBYE:
              myPrint("goodbye!", 1);
              backToBBMessagePage();
              break;
            case HELLO_ESP8266:
              myPrint("hello esp8266!", 1);
              backToBBMessagePage();
              break;
            case BB_MESSAGE_BACK:
              backToBBMessagePage();
              break;
          }  // 菜单项具体功能
        }
        break;
      }
  }
}
void backToHomePage(void) {
  page = PAGE_TIME;  // 回到初始页面
  push_count = 0;    // 重置进入界面时的初始选项
  optionConfirm = false;
  OLED_Clear();
  updateDateTimeDisplay();
}
void backToBBMessagePage(void) {
  page = PAGE_BB_MESSAGE;  // 回到BB机接收信息页面
  push_count = 0;          // 重置进入界面时的初始选项
  firstRefresh = true;
  optionConfirm = false;
  OLED_Clear();
}
// ==================== 从NTP同步本地变量 ====================
void syncFromNTP() {
  timer1.detach();  // 暂停定时器
  unsigned long epoch = timeClient.getEpochTime();
  time_t timestamp = epoch;  // 显式转换为 time_t
  struct tm* tm = localtime(&timestamp);

  year = tm->tm_year + 1900;
  month = tm->tm_mon + 1;
  day = tm->tm_mday;
  hour = tm->tm_hour;
  minute = tm->tm_min;
  second = tm->tm_sec;
  weekday = tm->tm_wday;

  timer1.attach(1, timer1_cb);  // 重启定时器
}

// ==================== 时间显示刷新 ====================
void updateDateTimeDisplay(void) {
  // 显示日期和时间
  char dateBuf[12];
  char timeBuf[12];
  formatDate(dateBuf);
  formatTime(timeBuf);

  OLED_ShowString(0, 0, dateBuf, 16);
  OLED_ShowString(0, 2, timeBuf, 16);
  OLED_ShowString(0, 4, weekday_abbr[weekday], 16);

  Serial.print(dateBuf);
  Serial.print(" ");
  Serial.println(timeBuf);
}
// ==================== 本地时间增加一秒（支持年月日进位） ====================
void updateDateTime() {
  if (++second < 60) return;
  second = 0;
  if (++minute < 60) return;
  minute = 0;
  if (++hour < 24) return;
  hour = 0;

  // 处理日期进位
  uint8_t maxDay = daysInMonth(year, month);
  if (++day <= maxDay) return;
  day = 1;
  if (++month <= 12) return;
  month = 1;
  year++;

  // 处理星期几进位
  if (++weekday <= 6) return;
  weekday = 0;
}

// ==================== 辅助函数：闰年判断 ====================
boolean isLeapYear(uint16_t y) {
  return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

// ==================== 辅助函数：当月天数 ====================
uint8_t daysInMonth(uint16_t y, uint8_t m) {
  static const uint8_t days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (m == 2 && isLeapYear(y)) return 29;
  return days[m - 1];
}

// ==================== 格式化日期 ====================
void formatDate(char* buf) {
  buf[0] = '0' + (year / 1000);
  buf[1] = '0' + ((year / 100) % 10);
  buf[2] = '0' + ((year / 10) % 10);
  buf[3] = '0' + (year % 10);
  buf[4] = '-';
  buf[5] = '0' + (month / 10);
  buf[6] = '0' + (month % 10);
  buf[7] = '-';
  buf[8] = '0' + (day / 10);
  buf[9] = '0' + (day % 10);
  buf[10] = '\0';
}

// ==================== 格式化时间 ====================
void formatTime(char* buf) {
  buf[0] = '0' + (hour / 10);
  buf[1] = '0' + (hour % 10);
  buf[2] = ':';
  buf[3] = '0' + (minute / 10);
  buf[4] = '0' + (minute % 10);
  buf[5] = ':';
  buf[6] = '0' + (second / 10);
  buf[7] = '0' + (second % 10);
  buf[8] = '\0';
}

// ==================== 格式化闹钟时间 ====================
void formatAlarmTime(char* buf) {
  if (alarmSet) {
    buf[0] = 'O';
    buf[1] = 'n';
    buf[2] = ' ';
  } else {
    buf[0] = 'O';
    buf[1] = 'f';
    buf[2] = 'f';
  }

  buf[3] = ' ';
  buf[4] = ' ';
  buf[5] = ' ';
  buf[6] = '0' + (alarmHour / 10);
  buf[7] = '0' + (alarmHour % 10);
  buf[8] = ':';
  buf[9] = '0' + (alarmMinute / 10);
  buf[10] = '0' + (alarmMinute % 10);
  buf[11] = '\0';
}

// ==================== 连接WiFi ====================
void connectToWiFi() {
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi connected");
}

// ==================== 以下为 OLED 底层驱动 ====================
void OLED_WR_Byte(uint8_t dat, uint8_t cmd) {
  if (cmd) OLED_DC_Set();
  else OLED_DC_Clr();
  OLED_CS_Clr();
  SPI.transfer(dat);
  OLED_CS_Set();
  OLED_DC_Set();
}

void OLED_Set_Pos(uint8_t x, uint8_t y) {
  OLED_WR_Byte(0xb0 + y, OLED_CMD);
  OLED_WR_Byte(((x & 0xf0) >> 4) | 0x10, OLED_CMD);
  OLED_WR_Byte((x & 0x0f), OLED_CMD);
}

void OLED_Clear(void) {
  for (uint8_t i = 0; i < 8; i++) {
    OLED_WR_Byte(0xb0 + i, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    for (uint8_t n = 0; n < 128; n++)
      OLED_WR_Byte(0, OLED_DATA);
  }
}

void OLED_ClearFirstTwoLines(void) {
  for (uint8_t page = 0; page < 4; page++) {
    OLED_WR_Byte(0xb0 + page, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    for (uint8_t col = 0; col < 128; col++) {
      OLED_WR_Byte(0, OLED_DATA);
    }
  }
}

void OLED_ClearLastTwoLines(void) {
  for (uint8_t page = 4; page < 8; page++) {
    OLED_WR_Byte(0xb0 + page, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    for (uint8_t col = 0; col < 128; col++) {
      OLED_WR_Byte(0, OLED_DATA);
    }
  }
}

void OLED_ShowString(uint8_t x, uint8_t y, const char* chr, uint8_t sizey) {
  while (*chr) {
    OLED_ShowChar(x, y, *chr++, sizey);
    x += (sizey == 8) ? 6 : (sizey / 2);
  }
}

void OLED_ShowChar(uint8_t x, uint8_t y, const uint8_t chr, uint8_t sizey) {
  uint8_t c = chr - ' ';
  uint8_t sizex = sizey / 2;
  uint16_t size1 = (sizey == 8) ? 6 : ((sizey / 8 + (sizey % 8 ? 1 : 0)) * sizex);
  OLED_Set_Pos(x, y);
  for (uint16_t i = 0; i < size1; i++) {
    if (i % sizex == 0 && sizey != 8) OLED_Set_Pos(x, y++);
    uint8_t temp;
    if (sizey == 8)
      temp = pgm_read_byte(&asc2_0806[c][i]);
    else if (sizey == 16)
      temp = pgm_read_byte(&asc2_1608[c][i]);
    else
      return;
    OLED_WR_Byte(temp, OLED_DATA);
  }
}

void OLED_Init(void) {
  OLED_RES_Clr();
  delay(200);
  OLED_RES_Set();

  OLED_WR_Byte(0xAE, OLED_CMD);
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0x10, OLED_CMD);
  OLED_WR_Byte(0xB0, OLED_CMD);
  OLED_WR_Byte(0x40, OLED_CMD);
  OLED_WR_Byte(0x81, OLED_CMD);
  OLED_WR_Byte(0x88, OLED_CMD);
  OLED_WR_Byte(0x82, OLED_CMD);
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0xA1, OLED_CMD);
  OLED_WR_Byte(0xA2, OLED_CMD);
  OLED_WR_Byte(0xA4, OLED_CMD);
  OLED_WR_Byte(0xA6, OLED_CMD);
  OLED_WR_Byte(0xA8, OLED_CMD);
  OLED_WR_Byte(0x3F, OLED_CMD);
  OLED_WR_Byte(0xC8, OLED_CMD);
  OLED_WR_Byte(0xD3, OLED_CMD);
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0xD5, OLED_CMD);
  OLED_WR_Byte(0xa0, OLED_CMD);
  OLED_WR_Byte(0xD9, OLED_CMD);
  OLED_WR_Byte(0x22, OLED_CMD);
  OLED_WR_Byte(0xdb, OLED_CMD);
  OLED_WR_Byte(0x40, OLED_CMD);
  OLED_WR_Byte(0x31, OLED_CMD);
  OLED_WR_Byte(0xad, OLED_CMD);
  OLED_WR_Byte(0x8b, OLED_CMD);
  OLED_Clear();
  OLED_WR_Byte(0xAF, OLED_CMD);
}

void maintainConnection() {
  if (WiFi.status() != WL_CONNECTED) {
    WiFi.disconnect();
    connectToWiFi();
  } else {
    Udp_Handler(Read_Udp());
  }
}
String Read_Udp() {
  String data = "";
  int packetSize = messageUdp.parsePacket();
  if (packetSize) {
    Serial.printf("Received UDP packet, size=%d\n", packetSize);
    memset(readData, 0x00, sizeof(readData));
    messageUdp.read(readData, 511);
    messageUdp.flush();
    for (int i = 0; i < packetSize; i++) {
      data += readData[i];
    }
  }
  return data;
}
void Udp_Handler(String data) {
  if (data != "") {
    Serial.println("接受到信息：\n");
    Serial.println(data);
    OLED_ClearFirstTwoLines();
    int separator = 0;
    int dataLength = data.length();
    for (int i = 0; i < dataLength; i++) {
      if (data[i] == '|') separator = i;
    }
    String time = "";
    String message = "";
    if (separator != dataLength) {
      for (int i = 0; i < separator; i++) {
        time += data[i];
      }
      for (int i = separator + 1; i < dataLength; i++) {
        message += data[i];
      }
    } else {
      message += data;
    }

    OLED_ShowString(0, 0, time.c_str(), 16);
    OLED_ShowString(0, 2, message.c_str(), 16);
    if (data == "open") {
      // digitalWrite(led, 1);     // LED开
      digitalWrite(buzzer, 0);  // 蜂鸣器响
      myPrint("open buzzer", 1);
    } else if (data == "close") {
      // digitalWrite(led, 0);     // LED关
      digitalWrite(buzzer, 1);  // 蜂鸣器关
      myPrint("close led", 1);
    } else if (data == "request") {
      // digitalWrite(led, 1);
      myPrint("get", 1);
    }
  }
}

void myPrint(String data, bool single) {
  if (single) {
    messageUdp.beginPacket(messageUdp.remoteIP(), messageUdp.remotePort());
  } else {
    messageUdp.beginPacket("", send_Port);
  }
  messageUdp.print(data);
  messageUdp.endPacket();
}
