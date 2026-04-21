#ifndef UI_H
#define UI_H

#include <Arduino.h>

// 页面状态枚举
enum PageState {
  PAGE_TIME,
  PAGE_ALARM,
  PAGE_BB_MESSAGE,
  PAGE_BB_OPTION,
  PAGE_BB_SEND_MESSAGE
};

// 闹钟页面选项
enum AlarmOption {
  HOUR_ADD,
  MINUTE_ADD,
  ALARM_CONFIRM,
  ALARM_CANCEL,
  ALARM_BACK
};

// BB机主菜单选项
enum BBOption {
  SEND_MESSAGE,
  PREVIOUS_MESSAGE,
  NEXT_MESSAGE,
  BB_HOME,
  BB_BACK
};

// 发送消息预设选项
enum BBSendMessageOption {
  HELLO_WORLD,
  I_LOVE_YOU,
  GOODBYE,
  HELLO_ESP8266,
  BB_MESSAGE_BACK
};

// 全局UI状态变量
extern PageState page;
extern AlarmOption alarmOption;
extern BBOption bbOption;
extern BBSendMessageOption bbSendMessageOption;
extern bool optionConfirm;
extern int push_count;
extern volatile bool selectRequest;
extern volatile bool confirmRequest;
extern bool firstRefresh;
extern bool hasMessage;

// UI 处理函数（在loop中调用）
void handleUI();

// 辅助函数
void backToHomePage();
void backToBBMessagePage();

#endif