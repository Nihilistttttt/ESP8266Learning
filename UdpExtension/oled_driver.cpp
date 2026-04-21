#include "oled_driver.h"
#include "oledfont.h"   // 字库头文件

// 引脚操作宏（直接使用数字引脚）
#define OLED_SCL_Clr() digitalWrite(OLED_SCL, LOW)
#define OLED_SCL_Set() digitalWrite(OLED_SCL, HIGH)
#define OLED_SDA_Clr() digitalWrite(OLED_SDA, LOW)
#define OLED_SDA_Set() digitalWrite(OLED_SDA, HIGH)
#define OLED_RES_Clr() digitalWrite(OLED_RES, LOW)
#define OLED_RES_Set() digitalWrite(OLED_RES, HIGH)
#define OLED_DC_Clr()  digitalWrite(OLED_DC, LOW)
#define OLED_DC_Set()  digitalWrite(OLED_DC, HIGH)
#define OLED_CS_Clr()  digitalWrite(OLED_CS, LOW)
#define OLED_CS_Set()  digitalWrite(OLED_CS, HIGH)

// 底层写入一个字节（硬件 SPI）
static void OLED_WR_Byte(uint8_t dat, uint8_t cmd) {
    if (cmd) OLED_DC_Set();
    else     OLED_DC_Clr();
    OLED_CS_Clr();
    SPI.transfer(dat);
    OLED_CS_Set();
    OLED_DC_Set();   // 恢复高电平
}

// 设置坐标
static void OLED_Set_Pos(uint8_t x, uint8_t y) {
    OLED_WR_Byte(0xb0 + y, OLED_CMD);
    OLED_WR_Byte(((x & 0xf0) >> 4) | 0x10, OLED_CMD);
    OLED_WR_Byte((x & 0x0f), OLED_CMD);
}

// m^n 函数（用于显示数字）
static uint32_t oled_pow(uint8_t m, uint8_t n) {
    uint32_t result = 1;
    while (n--) result *= m;
    return result;
}

// 初始化
void OLED_Init(void) {
    pinMode(OLED_SCL, OUTPUT);
    pinMode(OLED_SDA, OUTPUT);
    pinMode(OLED_RES, OUTPUT);
    pinMode(OLED_DC, OUTPUT);
    pinMode(OLED_CS, OUTPUT);

    // SPI 已在 main.ino 中初始化，这里不再重复初始化

    OLED_RES_Clr();
    delay(200);
    OLED_RES_Set();

    OLED_WR_Byte(0xAE, OLED_CMD); // display off
    OLED_WR_Byte(0x00, OLED_CMD); // set lower column address
    OLED_WR_Byte(0x10, OLED_CMD); // set higher column address
    OLED_WR_Byte(0xB0, OLED_CMD); // set page address
    OLED_WR_Byte(0x40, OLED_CMD); // set display start lines
    OLED_WR_Byte(0x81, OLED_CMD); // contract control
    OLED_WR_Byte(0x88, OLED_CMD); // 4d
    OLED_WR_Byte(0x82, OLED_CMD); // iref resistor set and adjust ISEG
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0xA1, OLED_CMD); // set segment remap 0xA0
    OLED_WR_Byte(0xA2, OLED_CMD); // set seg pads hardware configuration
    OLED_WR_Byte(0xA4, OLED_CMD); // Disable Entire Display On (0xA4/0xA5)
    OLED_WR_Byte(0xA6, OLED_CMD); // normal / reverse
    OLED_WR_Byte(0xA8, OLED_CMD); // multiplex ratio
    OLED_WR_Byte(0x3F, OLED_CMD); // duty = 1/64
    OLED_WR_Byte(0xC8, OLED_CMD); // Com scan direction 0XC0
    OLED_WR_Byte(0xD3, OLED_CMD); // set display offset
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0xD5, OLED_CMD); // set osc division
    OLED_WR_Byte(0xa0, OLED_CMD);
    OLED_WR_Byte(0xD9, OLED_CMD); // set pre-charge period
    OLED_WR_Byte(0x22, OLED_CMD);
    OLED_WR_Byte(0xdb, OLED_CMD); // set vcomh
    OLED_WR_Byte(0x40, OLED_CMD);
    OLED_WR_Byte(0x31, OLED_CMD); // Set pump 7.4v
    OLED_WR_Byte(0xad, OLED_CMD); // set charge pump enable
    OLED_WR_Byte(0x8b, OLED_CMD); // Set DC-DC enable (0x8a=disable; 0x8b=enable)
    OLED_Clear();
    OLED_WR_Byte(0xAF, OLED_CMD); // display on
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

void OLED_ShowChar(uint8_t x, uint8_t y, const uint8_t chr, uint8_t sizey) {
    uint8_t c = chr - ' ';
    uint8_t sizex = sizey / 2;
    uint16_t size1 = (sizey == 8) ? 6 : ((sizey / 8 + ((sizey % 8) ? 1 : 0)) * sizex);
    OLED_Set_Pos(x, y);
    for (uint16_t i = 0; i < size1; i++) {
        if (i % sizex == 0 && sizey != 8)
            OLED_Set_Pos(x, y++);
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

void OLED_ShowString(uint8_t x, uint8_t y, const char *chr, uint8_t sizey) {
    while (*chr) {
        OLED_ShowChar(x, y, *chr++, sizey);
        x += (sizey == 8) ? 6 : (sizey / 2);
    }
}

void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t sizey) {
    uint8_t t, m = 0;
    uint8_t enshow = 0;
    if (sizey == 8) m = 2;
    for (t = 0; t < len; t++) {
        uint32_t temp = (num / oled_pow(10, len - t - 1)) % 10;
        if (enshow == 0 && t < (len - 1)) {
            if (temp == 0) {
                OLED_ShowChar(x + (sizey / 2 + m) * t, y, ' ', sizey);
                continue;
            } else enshow = 1;
        }
        OLED_ShowChar(x + (sizey / 2 + m) * t, y, temp + '0', sizey);
    }
}

void OLED_ShowChinese(uint8_t x, uint8_t y, const uint8_t no, uint8_t sizey) {
    uint16_t size1 = (sizey / 8 + ((sizey % 8) ? 1 : 0)) * sizey;
    for (uint16_t i = 0; i < size1; i++) {
        if (i % sizey == 0) OLED_Set_Pos(x, y++);
        if (sizey == 16) {
            uint8_t temp = pgm_read_byte(&Hzk[no][i]);
            OLED_WR_Byte(temp, OLED_DATA);
        }
        // 可添加其他字号
    }
}

void OLED_DrawBMP(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, const uint8_t BMP[]) {
    uint16_t j = 0;
    sizey = sizey / 8 + ((sizey % 8) ? 1 : 0);
    for (uint8_t i = 0; i < sizey; i++) {
        OLED_Set_Pos(x, y + i);
        for (uint8_t m = 0; m < sizex; m++) {
            uint8_t temp = pgm_read_byte(&BMP[j++]);
            OLED_WR_Byte(temp, OLED_DATA);
        }
    }
}

void OLED_ColorTurn(uint8_t i) {
    if (!i) OLED_WR_Byte(0xA6, OLED_CMD);
    else    OLED_WR_Byte(0xA7, OLED_CMD);
}

void OLED_DisplayTurn(uint8_t i) {
    if (i == 0) {
        OLED_WR_Byte(0xC8, OLED_CMD);
        OLED_WR_Byte(0xA1, OLED_CMD);
    } else {
        OLED_WR_Byte(0xC0, OLED_CMD);
        OLED_WR_Byte(0xA0, OLED_CMD);
    }
}

void OLED_Display_On(void) {
    OLED_WR_Byte(0x8D, OLED_CMD);
    OLED_WR_Byte(0x14, OLED_CMD);
    OLED_WR_Byte(0xAF, OLED_CMD);
}

void OLED_Display_Off(void) {
    OLED_WR_Byte(0x8D, OLED_CMD);
    OLED_WR_Byte(0x10, OLED_CMD);
    OLED_WR_Byte(0xAE, OLED_CMD);
}