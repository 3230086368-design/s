/**
  ******************************************************************************
  * @file           : syn6288.h
  * @brief          : SYN6288语音合成芯片驱动头文件
  *                   USART2接口，波特率9600
  ******************************************************************************
  */

#ifndef __SYN6288_H
#define __SYN6288_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"

typedef enum {
    SYN_OK = 0,
    SYN_ERROR,
    SYN_BUSY
} SYN_Status_t;

void SYN6288_Init(void);
SYN_Status_t SYN6288_Speak(char *text);
SYN_Status_t SYN6288_Stop(void);
void SYN6288_Set_Volume(uint8_t volume);
void SYN6288_Set_Speed(uint8_t speed);

#ifdef __cplusplus
}
#endif

#endif
