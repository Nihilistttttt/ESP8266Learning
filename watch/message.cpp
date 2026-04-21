#include "time_manager.h"
#include "message.h"
#include "ui.h"
Message msgHistory[MAX_MESSAGE_COUNT];
uint8_t msgHistory_head;
uint8_t msgHistory_tail;
uint8_t msgHistory_count;
volatile uint8_t msgHistory_total;
volatile uint8_t msgHistory_preTotal;
uint8_t msgHistory_currentIndex;
uint8_t msgHistory_previousIndex;
bool isLookingHistory;
void message_reset(void) {
  msgHistory_head = 0;
  msgHistory_count = 0;
  msgHistory_tail = 0;
  msgHistory_currentIndex = 0;
  msgHistory_total = 0;
  msgHistory_preTotal = 0;
  memset(msgHistory, 0, sizeof(msgHistory));
  hasMessage = true;
  isLookingHistory = false;
}
void saveMessage(String time, String content, bool isSent) {
  msgHistory_total++;
  Message* pMessage = &msgHistory[msgHistory_head];
  strlcpy(pMessage->timeBuf, time.c_str(), sizeof(pMessage->timeBuf));
  strlcpy(pMessage->contentBuf, content.c_str(), sizeof(pMessage->contentBuf));
  pMessage->isSent = isSent;
  msgHistory_head = (msgHistory_head + 1) % MAX_MESSAGE_COUNT;
  if (msgHistory_count < MAX_MESSAGE_COUNT) {
    msgHistory_count++;
  } else {
    msgHistory_tail = (msgHistory_tail + 1) % MAX_MESSAGE_COUNT;
  }
}
// 加载当前索引的消息
bool loadMessage(Message* message) {
  if (msgHistory_count == 0) return false;
  if (msgHistory_currentIndex >= MAX_MESSAGE_COUNT) return false;
  Message* pMsg = &msgHistory[msgHistory_currentIndex];
  // 检查该位置是否有有效数据（通过判断 timeBuf 是否非空，简单方式）
  if (pMsg->timeBuf[0] == '\0') return false;
  strlcpy(message->timeBuf, pMsg->timeBuf, sizeof(message->timeBuf));
  strlcpy(message->contentBuf, pMsg->contentBuf, sizeof(message->contentBuf));
  message->isSent = pMsg->isSent;
  return true;
}

// 加载上一条消息（环形索引）
bool loadPreMessage(Message* message) {
  if (msgHistory_count == 0) return false;
  // 如果当前已是最旧消息，没有上一条
  if (msgHistory_currentIndex == msgHistory_tail) return false;
  uint8_t prevIndex = (msgHistory_currentIndex - 1 + MAX_MESSAGE_COUNT) % MAX_MESSAGE_COUNT;
  Message* pMsg = &msgHistory[prevIndex];
  if (pMsg->timeBuf[0] == '\0') return false;
  strlcpy(message->timeBuf, pMsg->timeBuf, sizeof(message->timeBuf));
  strlcpy(message->contentBuf, pMsg->contentBuf, sizeof(message->contentBuf));
  message->isSent = pMsg->isSent;
  return true;
}

// 查看下一条（更新的）消息
void message_next(void) {
  if (msgHistory_count == 0) return;
  uint8_t next = (msgHistory_currentIndex + 1) % MAX_MESSAGE_COUNT;
  // 最新消息索引 = (head - 1 + MAX) % MAX
  uint8_t latestIndex = (msgHistory_head - 1 + MAX_MESSAGE_COUNT) % MAX_MESSAGE_COUNT;
  // 如果 next 已经超过了最新消息（即 next == head），则停止
  if (next == msgHistory_head) return;
  msgHistory_currentIndex = next;
  // 如果已经回到最新消息，自动退出历史模式
  if (msgHistory_currentIndex == latestIndex) {
    isLookingHistory = false;
  }
}

// 查看上一条（更旧的）消息
void message_prev(void) {
  if (msgHistory_count == 0) return;
  // 如果已经是最旧消息，不能再往前
  if (msgHistory_currentIndex == msgHistory_tail) return;
  isLookingHistory = true;
  uint8_t prev = (msgHistory_currentIndex - 1 + MAX_MESSAGE_COUNT) % MAX_MESSAGE_COUNT;
  msgHistory_currentIndex = prev;
}