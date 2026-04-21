#include "alarm.h"

volatile uint8_t alarmHour = 0;
volatile uint8_t alarmMinute = 0;
volatile bool alarmSet = false;
volatile bool alarmRinging = false;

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