#ifndef ALARM_H
#define ALARM_H

#include <Arduino.h>

extern volatile uint8_t alarmHour;
extern volatile uint8_t alarmMinute;
extern volatile bool alarmSet;
extern volatile bool alarmRinging;

void formatAlarmTime(char* buf);   // 格式化闹钟显示字符串

#endif