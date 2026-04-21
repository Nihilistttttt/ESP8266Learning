#include "ui.h"
#include "display.h"
#include "time_manager.h"
#include "alarm.h"
#include "udp_comm.h"
#include "config.h"
#include "message.h"
#include <Ticker.h>

// 定义UI全局变量
PageState page = PAGE_TIME;
AlarmOption alarmOption = ALARM_BACK;
BBOption bbOption = BB_BACK;
BBSendMessageOption bbSendMessageOption = BB_MESSAGE_BACK;
bool optionConfirm = false;
int push_count = 0;
volatile bool selectRequest = false;
volatile bool confirmRequest = false;
bool firstRefresh = false;
bool hasMessage = false;

// 外部声明
extern Ticker timer1;
extern volatile bool timeChanged;
extern volatile uint8_t buzzerFlip;

void backToHomePage() {
  page = PAGE_TIME;
  push_count = 0;
  optionConfirm = false;
  OLED_Clear();
  updateDateTimeDisplay();
}

void backToBBMessagePage() {
  page = PAGE_BB_MESSAGE;
  push_count = 0;
  firstRefresh = true;
  optionConfirm = false;
  OLED_Clear();
}

void handleUI() {
  // 处理按键请求（带消抖）
  if (selectRequest) {
    delay(50);
    if (digitalRead(selectButton) == LOW) {
      switch (page) {
        case PAGE_TIME:
          page = PAGE_ALARM;
          push_count = 0;
          firstRefresh = true;
          if (alarmRinging) {
            alarmRinging = false;
            alarmSet = false;
            digitalWrite(buzzer, HIGH);
          }
          if (!alarmSet) {
            alarmHour = hour;
            alarmMinute = minute;
          }
          break;
        case PAGE_ALARM:
          switch (push_count++ % 5) {
            case 0: alarmOption = HOUR_ADD; break;
            case 1: alarmOption = MINUTE_ADD; break;
            case 2: alarmOption = ALARM_CONFIRM; break;
            case 3: alarmOption = ALARM_CANCEL; break;
            case 4: alarmOption = ALARM_BACK; break;
          }
          break;
        case PAGE_BB_MESSAGE:
          page = PAGE_BB_OPTION;
          push_count = 0;
          firstRefresh = true;
          break;
        case PAGE_BB_OPTION:
          switch (push_count++ % 5) {
            case 0: bbOption = SEND_MESSAGE; break;
            case 1: bbOption = PREVIOUS_MESSAGE; break;
            case 2: bbOption = NEXT_MESSAGE; break;
            case 3: bbOption = BB_HOME; break;
            case 4: bbOption = BB_BACK; break;
          }
          break;
        case PAGE_BB_SEND_MESSAGE:
          switch (push_count++ % 5) {
            case 0: bbSendMessageOption = HELLO_WORLD; break;
            case 1: bbSendMessageOption = I_LOVE_YOU; break;
            case 2: bbSendMessageOption = GOODBYE; break;
            case 3: bbSendMessageOption = HELLO_ESP8266; break;
            case 4: bbSendMessageOption = BB_MESSAGE_BACK; break;
          }
          break;
      }
    }
    selectRequest = false;
  }

  if (confirmRequest) {
    delay(50);
    if (digitalRead(confirmButton) == LOW) {
      switch (page) {
        case PAGE_TIME:
          page = PAGE_BB_MESSAGE;
          push_count = 0;
          firstRefresh = true;
          break;
        case PAGE_ALARM:
        case PAGE_BB_MESSAGE:
        case PAGE_BB_OPTION:
        case PAGE_BB_SEND_MESSAGE:
          optionConfirm = true;
          break;
      }
    }
    confirmRequest = false;
  }

  // 页面渲染与逻辑
  switch (page) {
    case PAGE_TIME:
      if (timeChanged) {
        timeChanged = false;
        updateDateTimeDisplay();
      }
      break;

    case PAGE_ALARM:
      {
        char timeBuf[12];
        char option[12] = "   ";
        static char lastTimeBuf[12] = { 0 };
        static AlarmOption lastAlarmOption = ALARM_BACK;
        formatAlarmTime(timeBuf);
        bool needRefresh = (lastAlarmOption != alarmOption) || (strcmp(lastTimeBuf, timeBuf) != 0);
        if (needRefresh || firstRefresh) {
          if (firstRefresh) alarmOption = ALARM_BACK;
          firstRefresh = false;
          OLED_Clear();
          memcpy(lastTimeBuf, timeBuf, sizeof(lastTimeBuf));
          lastAlarmOption = alarmOption;
          OLED_ShowString(0, 0, timeBuf, 16);
          const char *preOption = "", *selOption = "", *posOption = "";
          switch (alarmOption) {
            case HOUR_ADD:
              preOption = "      back      ";
              selOption = "->   hour++   <-";
              posOption = "    minute++    ";
              break;
            case MINUTE_ADD:
              preOption = "     hour++     ";
              selOption = "->  minute++  <-";
              posOption = "    confirm     ";
              break;
            case ALARM_CONFIRM:
              preOption = "    minute++    ";
              selOption = "->  confirm   <-";
              posOption = "     cancel     ";
              break;
            case ALARM_CANCEL:
              preOption = "    confirm     ";
              selOption = "->   cancel   <-";
              posOption = "      back      ";
              break;
            case ALARM_BACK:
              preOption = "     cancel     ";
              selOption = "->    back    <-";
              posOption = "     hour++     ";
              break;
          }
          OLED_ShowString(0, 2, preOption, 16);
          OLED_ShowString(0, 4, selOption, 16);
          OLED_ShowString(0, 6, posOption, 16);
        }
        if (optionConfirm) {
          optionConfirm = false;
          switch (alarmOption) {
            case HOUR_ADD:
              if (++alarmHour > 23) alarmHour = 0;
              break;
            case MINUTE_ADD:
              if (++alarmMinute > 59) alarmMinute = 0;
              break;
            case ALARM_CONFIRM:
              alarmSet = true;
              backToHomePage();
              break;
            case ALARM_CANCEL:
              alarmSet = false;
              backToHomePage();
              break;
            case ALARM_BACK:
              backToHomePage();
              break;
          }
        }
        break;
      }

    case PAGE_BB_MESSAGE:
      // 首次进入且无消息时的提示
      if (firstRefresh && msgHistory_count == 0) {
        firstRefresh = false;
        OLED_Clear();
        OLED_ShowString(0, 0, "BB Mode", 16);
        OLED_ShowString(0, 2, "Waiting for UDP.", 16);
      }

      maintainConnection();  // 接收UDP消息，可能更新 msgHistory_total

      // 刷新条件：新消息到达 或 首次进入且有消息 或 历史浏览时索引变化
      if (msgHistory_total != msgHistory_preTotal || (firstRefresh && msgHistory_count != 0)
          || (isLookingHistory && (msgHistory_previousIndex != msgHistory_currentIndex))) {
        firstRefresh = false;
        msgHistory_preTotal = msgHistory_total;
        msgHistory_previousIndex = msgHistory_currentIndex;
        OLED_Clear();

        // 如果没有处于历史浏览模式，将当前索引指向最新消息
        if (!isLookingHistory) {
          if (msgHistory_count > 0) {
            msgHistory_currentIndex = (msgHistory_head - 1 + MAX_MESSAGE_COUNT) % MAX_MESSAGE_COUNT;
          }
        } else {
          // 如果当前索引恰好是最新消息，则自动退出历史模式
          uint8_t latestIndex = (msgHistory_head - 1 + MAX_MESSAGE_COUNT) % MAX_MESSAGE_COUNT;
          if (msgHistory_currentIndex == latestIndex) {
            isLookingHistory = false;
          }
        }

        // 显示当前消息（下边两行）
        Message curMessage;
        if (loadMessage(&curMessage)) {
          if (curMessage.isSent) {
            OLED_ShowStringRightAlign(4, curMessage.timeBuf, 16);
            OLED_ShowStringRightAlign(6, curMessage.contentBuf, 16);
          } else {
            OLED_ShowString(0, 4, curMessage.timeBuf, 16);
            OLED_ShowString(0, 6, curMessage.contentBuf, 16);
          }
        } else {
          // 无有效消息时清空显示区域
          OLED_ShowString(0, 4, "                ", 16);
          OLED_ShowString(0, 6, "                ", 16);
        }

        // 显示上一条消息（上边两行），若无则清空
        Message preMessage;
        if (loadPreMessage(&preMessage)) {
          if (preMessage.isSent) {
            OLED_ShowStringRightAlign(0, preMessage.timeBuf, 16);
            OLED_ShowStringRightAlign(2, preMessage.contentBuf, 16);
          } else {
            OLED_ShowString(0, 0, preMessage.timeBuf, 16);
            OLED_ShowString(0, 2, preMessage.contentBuf, 16);
          }
        } else {
          OLED_ShowString(0, 0, "                ", 16);
          OLED_ShowString(0, 2, "                ", 16);
        }
      }

      // 按确定键返回主页
      if (optionConfirm) {
        optionConfirm = false;
        isLookingHistory = false;
        backToHomePage();
      }
      break;

    case PAGE_BB_OPTION:
      {
        static BBOption lastBBOption = BB_BACK;
        bool needRefresh = (lastBBOption != bbOption);
        if (needRefresh || firstRefresh) {
          if (firstRefresh) bbOption = BB_BACK;
          firstRefresh = false;
          lastBBOption = bbOption;
          const char *preOption = "", *selOption = "", *posOption = "";
          switch (bbOption) {
            case SEND_MESSAGE:
              preOption = "      back      ";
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
              posOption = "      home      ";
              break;
            case BB_HOME:
              preOption = "    next msg    ";
              selOption = "->    home    <-";
              posOption = "      back      ";
              break;
            case BB_BACK:
              preOption = "      home      ";
              selOption = "->    back    <-";
              posOption = "    send msg    ";
              break;
          }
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
              page = PAGE_BB_SEND_MESSAGE;
              push_count = 0;
              firstRefresh = true;
              break;
            case PREVIOUS_MESSAGE:
              message_prev();
              backToBBMessagePage();
              break;
            case NEXT_MESSAGE:
              message_next();
              backToBBMessagePage();
              break;
            case BB_HOME:
              backToHomePage();
              isLookingHistory = false;
              break;
            case BB_BACK:
              backToBBMessagePage();
              break;
          }
        }
        break;
      }

    case PAGE_BB_SEND_MESSAGE:
      {
        static BBSendMessageOption lastSendOpt = BB_MESSAGE_BACK;
        bool needRefresh = (lastSendOpt != bbSendMessageOption);
        if (needRefresh || firstRefresh) {
          if (firstRefresh) bbSendMessageOption = BB_MESSAGE_BACK;
          firstRefresh = false;
          lastSendOpt = bbSendMessageOption;
          const char *preOption = "", *selOption = "", *posOption = "";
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
          }
          OLED_Clear();
          OLED_ShowString(0, 0, "want to send:", 16);
          OLED_ShowString(0, 2, preOption, 16);
          OLED_ShowString(0, 4, selOption, 16);
          OLED_ShowString(0, 6, posOption, 16);
        }
        if (optionConfirm) {
          optionConfirm = false;
          char timeBuf[10];
          formatTime(timeBuf);
          switch (bbSendMessageOption) {
            case HELLO_WORLD:
              Write_Udp(timeBuf, "hello world!", 1);
              backToBBMessagePage();
              break;
            case I_LOVE_YOU:
              Write_Udp(timeBuf, "I love you", 1);
              backToBBMessagePage();
              break;
            case GOODBYE:
              Write_Udp(timeBuf, "goodbye", 1);
              backToBBMessagePage();
              break;
            case HELLO_ESP8266:
              Write_Udp(timeBuf, "hello esp8266!", 1);
              backToBBMessagePage();
              break;
            case BB_MESSAGE_BACK:
              backToBBMessagePage();
              break;
          }
        }
        break;
      }
  }
}