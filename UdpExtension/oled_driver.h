#ifndef OLED_DRIVER_H
#define OLED_DRIVER_H

#include <Arduino.h>
#include <SPI.h>

// 引脚定义（根据你的实际接线修改）
#define OLED_SCL   14
#define OLED_SDA   13
#define OLED_RES   4
#define OLED_DC    0
#define OLED_CS    5

// 命令/数据
#define OLED_CMD   0
#define OLED_DATA  1

// 初始化 OLED
void OLED_Init(void);

// 清屏
void OLED_Clear(void);

// 显示字符
void OLED_ShowChar(uint8_t x, uint8_t y, const uint8_t chr, uint8_t sizey);

// 显示字符串
void OLED_ShowString(uint8_t x, uint8_t y, const char *chr, uint8_t sizey);

// 显示数字
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t sizey);

// 显示汉字（需要字库支持）
void OLED_ShowChinese(uint8_t x, uint8_t y, const uint8_t no, uint8_t sizey);

// 显示图片（BMP 点阵）
void OLED_DrawBMP(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, const uint8_t BMP[]);

// 反色显示
void OLED_ColorTurn(uint8_t i);

// 屏幕旋转 180 度
void OLED_DisplayTurn(uint8_t i);

// 开启/关闭显示
void OLED_Display_On(void);
void OLED_Display_Off(void);

#endif