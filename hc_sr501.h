/**
  ******************************************************************************
  * @file           : hc_sr501.h
  * @brief          : HC-SR501人体红外传感器驱动头文件
  *                   GPIO输入引脚 (PA0)，上拉
  ******************************************************************************
  */

#ifndef __HC_SR501_H
#define __HC_SR501_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"

#define HC_SR501_PIN GPIO_PIN_0
#define HC_SR501_PORT GPIOA

void HC_SR501_Init(void);
uint8_t HC_SR501_Read(void);
uint8_t HC_SR501_Is_Motion_Detected(void);

#ifdef __cplusplus
}
#endif

#endif
