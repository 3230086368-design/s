/**
  ******************************************************************************
  * @file           : oled.h
  * @brief          : OLED 显示驱动头文件 - SSD1306 128x64
  *                   硬件I2C版本 (参考 STM32L151C8T6 基础例程)
  *                   基于 STM32L151C8T6 HAL 库 (PB6 SCL / PB7 SDA)
  ******************************************************************************
  */

#ifndef __OLED_H
#define __OLED_H

#include "main.h"
#include "stdlib.h"

/****************             *******************
STM32L151C8T6
* 文件                   :       OLED 显示驱动头文件
* 版本                   :       V2.0 (硬件I2C, 参考基础例程)
* 日期                   :       2026-05-19
* MCU                    :       STM32L151C8T6
* 接口                   :       硬件 I2C1 (PB6 SCL, PB7 SDA)
**********************BEGIN***********************/

#define OLED_CMD  0
#define OLED_DATA 1

#define OLED_DEBUG 1

void OLED_ClearPoint(uint8_t x, uint8_t y);
void OLED_ColorTurn(uint8_t i);
void OLED_DisplayTurn(uint8_t i);
uint8_t OLED_WR_Byte(uint8_t dat, uint8_t mode);
void OLED_DisPlay_On(void);
void OLED_DisPlay_Off(void);
void OLED_Refresh(void);
void OLED_Clear(void);
void OLED_Fill(unsigned char fill_Data);
void OLED_CLS(void);
void OLED_ON(void);
void OLED_OFF(void);
void OLED_SetPos(unsigned char x, unsigned char y);
void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t);
void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode);
void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r);
void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode);
void OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode);
void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode);
void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode);
void OLED_ScrollDisplay(uint8_t num, uint8_t space, uint8_t mode);
void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode);
void OLED_ShowStr(unsigned char x, unsigned char y, unsigned char ch[], unsigned char TextSize);
void OLED_ShowCN(unsigned char x, unsigned char y, unsigned char N);
void OLED_DrawBMP(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char BMP[]);
uint8_t OLED_Init(void);
uint8_t OLED_I2C_Scan(void);

#endif
