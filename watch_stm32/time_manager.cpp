#include "time_manager.h"
#include "display.h"
#include <time.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Ticker.h>
#include "config.h"
// 定义时间变量
volatile uint16_t year = 2025;
volatile uint8_t month = 1;
volatile uint8_t day = 1;
volatile uint8_t hour = 0;
volatile uint8_t minute = 0;
volatile uint8_t second = 0;
volatile uint8_t weekday = 0;
volatile bool timeChanged = false;                                                 // 标记时间已更新，供显示刷新
const char* weekday_abbr[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };  // 星期几对应表

// ==================== 外部依赖 ====================
extern NTPClient timeClient;  // NTPClient对象，在 main.ino 中定义
extern Ticker onSecondTimer;  // 定时器对象，在 main.ino 中定义
extern void onSecondTick();   // 定时器回调，在 main.ino 中定义

void syncFromNTP() {
  onSecondTimer.detach();                           // 暂停定时器，避免发生时间更新冲突
  unsigned long epoch = timeClient.getEpochTime();  // 存储从NTP服务器获取的UTC时间戳（自 1970-01-01 00:00:00 起的秒数）
  time_t timestamp = epoch;                         // 转换为标准C库兼容的time_t类型，便于后续函数识别
  struct tm* tm = localtime(&timestamp);            // 转化为本地时间的年/月/日/时/分/秒结构体

  year = tm->tm_year + 1900;
  month = tm->tm_mon + 1;
  day = tm->tm_mday;
  hour = tm->tm_hour;
  minute = tm->tm_min;
  second = tm->tm_sec;
  weekday = tm->tm_wday;

  onSecondTimer.attach(1, onSecondTick);  // 重启定时器，恢复正常时间更新
}

void updateDateTime() {
  // 处理时分秒进位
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
// 判断闰年
boolean isLeapYear(uint16_t y) {
  return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}
// 获取特定月份对应天数
uint8_t daysInMonth(uint16_t y, uint8_t m) {
  static const uint8_t days[] = { 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };
  if (m == 2 && isLeapYear(y)) return 29;
  return days[m - 1];
}
// 格式化日期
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
// 格式化时间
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


// 计算 Unix 时间戳（UTC）
uint32_t formatTimeStamp(void) {
    // 读取全局时间变量到局部（避免中断干扰）
    uint16_t y = year;
    uint8_t mo = month;
    uint8_t d = day;
    uint8_t h = hour;
    uint8_t mi = minute;
    uint8_t s = second;

    if (y < 1970) return 0;

    // 1. 累加从 1970 年到 y-1 年的总天数
    uint32_t days = 0;
    for (uint16_t yr = 1970; yr < y; yr++) {
        days += isLeapYear(yr) ? 366 : 365;
    }

    // 2. 累加当年到 mo-1 月的天数
    static const uint8_t month_days[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    for (uint8_t m = 1; m < mo; m++) {
        days += month_days[m - 1];
        if (m == 2 && isLeapYear(y)) days++;   // 闰年二月多一天
    }

    // 3. 加上当月已过的天数（day-1）
    days += (d - 1);

    // 4. 转换为秒并加上当天的时间
    uint32_t timestamp = days * 86400 + h * 3600 + mi * 60 + s;

    return timestamp;
}

FrameState frameState = WAIT_HEADER;
uint8_t PayloadData[512];
uint16_t PayloadLen = 0;
// 更新初始页面日期、时间、星期几的显示
void updateDateTimeDisplay(void) {
  char dateBuf[12];
  char timeBuf[12];
  char DateTime[32];
  formatDate(dateBuf);
  formatTime(timeBuf);

  OLED_ShowString(0, 0, dateBuf, 16);
  OLED_ShowString(0, 2, timeBuf, 16);
  OLED_ShowString(0, 4, weekday_abbr[weekday], 16);

  if (Serial.isRxEnabled()) {
    char Byte = Serial.read();
    switch (frameState) {
      case WAIT_HEADER:
        {
          if (Byte == FRAME_HEAD) {
            frameState = IN_PAYLOAD;
          }
          break;
        }
      case IN_PAYLOAD:
        {
          if (Byte == FRAME_TAIL1) {
            frameState = WAIT_CR;
            break;
          }
          PayloadData[PayloadLen++] = Byte;
          break;
        }
      case WAIT_CR:
        {
          if (Byte == FRAME_TAIL2) {
            sprintf(DateTime, "%c%c%hu%02hhu%02hhu%02hhu%02hhu%02hhu%hhu%c%c",
                    FRAME_HEAD, CMD_TIME, year, month, day, hour, minute, second, weekday, FRAME_TAIL1, FRAME_TAIL2);

            // 然后发送 idx 个字节
            Serial.print(DateTime);
          }
          frameState = WAIT_HEADER;
          break;
        }
    }
  }
}