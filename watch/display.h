#ifndef DISPLAY_H
#define DISPLAY_H

#include <Arduino.h>

void OLED_WR_Byte(uint8_t dat, uint8_t cmd);
void OLED_Set_Pos(uint8_t x, uint8_t y);
void OLED_Init(void);
void OLED_Clear(void);
void OLED_ClearFirstTwoLines(void);
void OLED_ClearLastTwoLines(void);
void OLED_ShowString(uint8_t x, uint8_t y, const char* chr, uint8_t sizey);
void OLED_ShowStringRightAlign(uint8_t y, const char* chr, uint8_t sizey);
void OLED_ShowChar(uint8_t x, uint8_t y, const uint8_t chr, uint8_t sizey);

#endif