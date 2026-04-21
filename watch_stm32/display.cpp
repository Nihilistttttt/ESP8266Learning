#include "display.h"
#include "config.h"
#include <SPI.h>
#include <pgmspace.h>  // 用于 pgm_read_byte
#include "oledfont.h"
// 外部字库声明（在 oledfont.h 中定义）
extern const unsigned char asc2_0806[][6];
extern const unsigned char asc2_1608[][16];

void OLED_WR_Byte(uint8_t dat, uint8_t cmd) {
  if (cmd) OLED_DC_Set();
  else OLED_DC_Clr();
  OLED_CS_Clr();
  SPI.transfer(dat);
  OLED_CS_Set();
  OLED_DC_Set();
}

void OLED_Set_Pos(uint8_t x, uint8_t y) {
  OLED_WR_Byte(0xb0 + y, OLED_CMD);
  OLED_WR_Byte(((x & 0xf0) >> 4) | 0x10, OLED_CMD);
  OLED_WR_Byte((x & 0x0f), OLED_CMD);
}

void OLED_Clear(void) {
  for (uint8_t i = 0; i < 8; i++) {
    OLED_WR_Byte(0xb0 + i, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    for (uint8_t n = 0; n < 128; n++)
      OLED_WR_Byte(0, OLED_DATA);
  }
}

void OLED_ClearFirstTwoLines(void) {
  for (uint8_t page = 0; page < 4; page++) {
    OLED_WR_Byte(0xb0 + page, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    for (uint8_t col = 0; col < 128; col++) {
      OLED_WR_Byte(0, OLED_DATA);
    }
  }
}

void OLED_ClearLastTwoLines(void) {
  for (uint8_t page = 4; page < 8; page++) {
    OLED_WR_Byte(0xb0 + page, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    for (uint8_t col = 0; col < 128; col++) {
      OLED_WR_Byte(0, OLED_DATA);
    }
  }
}

void OLED_ShowString(uint8_t x, uint8_t y, const char* chr, uint8_t sizey) {
  while (*chr) {
    OLED_ShowChar(x, y, *chr++, sizey);
    x += (sizey == 8) ? 6 : (sizey / 2);
  }
}
void OLED_ShowStringRightAlign(uint8_t y, const char* chr, uint8_t sizey) {
    // 1. 计算字符串总宽度
    uint16_t strWidth = 0;
    uint8_t charWidth = (sizey == 8) ? 6 : (sizey / 2);   // 8x16字体宽8，6x8字体宽6
    const char* p = chr;
    while (*p) {
        strWidth += charWidth;
        p++;
    }
    // 2. 计算起始 X 坐标（右对齐）
    uint8_t startX = (strWidth >= 128) ? 0 : (128 - strWidth);
    // 3. 调用原有的左对齐显示函数
    OLED_ShowString(startX, y, chr, sizey);
}


void OLED_ShowChar(uint8_t x, uint8_t y, const uint8_t chr, uint8_t sizey) {
  uint8_t c = chr - ' ';
  uint8_t sizex = sizey / 2;
  uint16_t size1 = (sizey == 8) ? 6 : ((sizey / 8 + (sizey % 8 ? 1 : 0)) * sizex);
  OLED_Set_Pos(x, y);
  for (uint16_t i = 0; i < size1; i++) {
    if (i % sizex == 0 && sizey != 8) OLED_Set_Pos(x, y++);
    uint8_t temp;
    if (sizey == 8)
      temp = pgm_read_byte(&asc2_0806[c][i]);
    else if (sizey == 16)
      temp = pgm_read_byte(&asc2_1608[c][i]);
    else
      return;
    OLED_WR_Byte(temp, OLED_DATA);
  }
}

void OLED_Init(void) {
  OLED_RES_Clr();
  delay(200);
  OLED_RES_Set();

  OLED_WR_Byte(0xAE, OLED_CMD);
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0x10, OLED_CMD);
  OLED_WR_Byte(0xB0, OLED_CMD);
  OLED_WR_Byte(0x40, OLED_CMD);
  OLED_WR_Byte(0x81, OLED_CMD);
  OLED_WR_Byte(0x88, OLED_CMD);
  OLED_WR_Byte(0x82, OLED_CMD);
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0xA1, OLED_CMD);
  OLED_WR_Byte(0xA2, OLED_CMD);
  OLED_WR_Byte(0xA4, OLED_CMD);
  OLED_WR_Byte(0xA6, OLED_CMD);
  OLED_WR_Byte(0xA8, OLED_CMD);
  OLED_WR_Byte(0x3F, OLED_CMD);
  OLED_WR_Byte(0xC8, OLED_CMD);
  OLED_WR_Byte(0xD3, OLED_CMD);
  OLED_WR_Byte(0x00, OLED_CMD);
  OLED_WR_Byte(0xD5, OLED_CMD);
  OLED_WR_Byte(0xa0, OLED_CMD);
  OLED_WR_Byte(0xD9, OLED_CMD);
  OLED_WR_Byte(0x22, OLED_CMD);
  OLED_WR_Byte(0xdb, OLED_CMD);
  OLED_WR_Byte(0x40, OLED_CMD);
  OLED_WR_Byte(0x31, OLED_CMD);
  OLED_WR_Byte(0xad, OLED_CMD);
  OLED_WR_Byte(0x8b, OLED_CMD);
  OLED_Clear();
  OLED_WR_Byte(0xAF, OLED_CMD);
}