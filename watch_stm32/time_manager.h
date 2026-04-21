#ifndef TIME_MANAGER_H
#define TIME_MANAGER_H

#include <Arduino.h>

// 全局时间变量（volatile 供中断使用）
extern volatile uint16_t year;
extern volatile uint8_t month;
extern volatile uint8_t day;
extern volatile uint8_t hour;
extern volatile uint8_t minute;
extern volatile uint8_t second;
extern volatile uint8_t weekday;
extern volatile bool timeChanged;            // 标记时间已更新，供显示刷新
extern const char* weekday_abbr[];           // 星期几对应表
void syncFromNTP();                          // 从NTP获取完整时间并更新本地变量
void updateDateTime();                       // 本地时间增加1秒（处理年月日进位）
void formatDate(char* buf);                  // 格式化日期 YYYY-MM-DD
void formatTime(char* buf);                  // 格式化时间 HH:MM:SS
boolean isLeapYear(uint16_t y);              // 判断闰年
uint8_t daysInMonth(uint16_t y, uint8_t m);  // 获取特定月份对应天数
void updateDateTimeDisplay(void);            // 将当前时间显示到OLED（实际调用显示模块）
uint32_t formatTimeStamp(void);
#endif