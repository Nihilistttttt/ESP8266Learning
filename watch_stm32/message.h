#ifndef __MESSAGE_H
#define __MESSAGE_H
#define MAX_MESSAGE_LENGTH 33
#define MAX_MESSAGE_COUNT 32
typedef struct {
  char timeBuf[10];
  char contentBuf[MAX_MESSAGE_LENGTH];
  bool isSent;
} Message;
extern Message msgHistory[MAX_MESSAGE_COUNT];
extern uint8_t msgHistory_head;
extern uint8_t msgHistory_tail;
extern uint8_t msgHistory_count;
extern volatile uint8_t msgHistory_total;
extern volatile uint8_t msgHistory_preTotal;
extern uint8_t msgHistory_currentIndex;
extern uint8_t msgHistory_previousIndex;
extern bool isLookingHistory;
void message_reset(void);
void saveMessage(String time, String content, bool isSent);
bool loadPreMessage(Message* message);
bool loadMessage(Message* message);
void message_prev(void);
void message_next(void);

#endif