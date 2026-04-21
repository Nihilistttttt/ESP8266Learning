#include "time_manager.h"
#include "display.h"
#include <time.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Ticker.h>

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
// 更新初始页面日期、时间、星期几的显示
void updateDateTimeDisplay(void) {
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