/**
  ******************************************************************************
  * @file           : keypad.h
  * @brief          : 矩阵键盘驱动头文件
  *                   4x4矩阵键盘，PA4-PA7为行，PB0-PB3为列
  ******************************************************************************
  */

#ifndef __KEYPAD_H
#define __KEYPAD_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"

#define KEY_NONE 0xFF

#define ROW1_PIN GPIO_PIN_4
#define ROW2_PIN GPIO_PIN_5
#define ROW3_PIN GPIO_PIN_6
#define ROW4_PIN GPIO_PIN_7

#define COL1_PIN GPIO_PIN_0
#define COL2_PIN GPIO_PIN_1
#define COL3_PIN GPIO_PIN_2
#define COL4_PIN GPIO_PIN_3

void Keypad_Init(void);
char Keypad_Scan(void);

#ifdef __cplusplus
}
#endif

#endif
