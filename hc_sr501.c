/**
  ******************************************************************************
  * @file           : hc_sr501.c
  * @brief          : HC-SR501人体红外传感器驱动实现
  ******************************************************************************
  */

#include "hc_sr501.h"
#include "main.h"

void HC_SR501_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    __HAL_RCC_GPIOA_CLK_ENABLE();
    
    GPIO_InitStruct.Pin = HC_SR501_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(HC_SR501_PORT, &GPIO_InitStruct);
}

uint8_t HC_SR501_Read(void) {
    return HAL_GPIO_ReadPin(HC_SR501_PORT, HC_SR501_PIN);
}

uint8_t HC_SR501_Is_Motion_Detected(void) {
    return HAL_GPIO_ReadPin(HC_SR501_PORT, HC_SR501_PIN) == GPIO_PIN_SET;
}
