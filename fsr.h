/**
  ******************************************************************************
  * @file           : fsr.h
  * @brief          : FSR压力传感器驱动头文件
  *                   ADC1通道1 (PA1)
  ******************************************************************************
  */

#ifndef __FSR_H
#define __FSR_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"

#define FSR_THRESHOLD_LOW 1000
#define FSR_THRESHOLD_MEDIUM 2000
#define FSR_THRESHOLD_HIGH 3000

void FSR_Init(void);
uint16_t FSR_Read(void);
uint8_t FSR_Get_Pressure_Level(void);
void FSR_Calibrate(void);

#ifdef __cplusplus
}
#endif

#endif
