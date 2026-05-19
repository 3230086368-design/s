/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : STM32矩阵键盘+OLED+WiFi+语音+传感器系统 - 头文件
  *                   基于STM32L151C8T6 + HAL库
  ******************************************************************************
  * @attention
  *       硬件连接:
  *       ESP8266:PA9(TX), PA10(RX), USART1, 波特率115200
  *       SYN6288:PA2(TX), PA3(RX), USART2, 波特率9600
  *       OLED:PB6(SCL), PB7(SDA), I2C1
  *       HC-SR501红外传感器:PA0, GPIO输入, 上拉
  *       FSR压力传感器:PA1, ADC1通道1
  *       矩阵键盘:PA4-PA7(行), PB0-PB3(列), 上拉
  ******************************************************************************
  */

#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"
#include "stm32l1xx.h"

extern UART_HandleTypeDef huart1;
extern UART_HandleTypeDef huart2;
extern I2C_HandleTypeDef hi2c1;
extern ADC_HandleTypeDef hadc1;

void Error_Handler(void);

#ifdef __cplusplus
}
#endif

#endif 
