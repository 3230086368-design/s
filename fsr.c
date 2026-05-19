/**
  ******************************************************************************
  * @file           : fsr.c
  * @brief          : FSR压力传感器驱动实现
  ******************************************************************************
  */

#include "fsr.h"
#include "main.h"

extern ADC_HandleTypeDef hadc1;

static uint16_t fsr_zero_offset = 0;

void FSR_Init(void) {
    HAL_Delay(10);
}

uint16_t FSR_Read(void) {
    uint16_t adc_value = 0;
    
    HAL_ADC_Start(&hadc1);
    if (HAL_ADC_PollForConversion(&hadc1, 100) == HAL_OK) {
        adc_value = HAL_ADC_GetValue(&hadc1);
    }
    HAL_ADC_Stop(&hadc1);
    
    return adc_value;
}

uint8_t FSR_Get_Pressure_Level(void) {
    uint16_t value = FSR_Read();
    
    if (value < fsr_zero_offset + FSR_THRESHOLD_LOW) {
        return 0;
    } else if (value < fsr_zero_offset + FSR_THRESHOLD_MEDIUM) {
        return 1;
    } else if (value < fsr_zero_offset + FSR_THRESHOLD_HIGH) {
        return 2;
    } else {
        return 3;
    }
}

void FSR_Calibrate(void) {
    uint32_t sum = 0;
    const uint8_t samples = 100;
    
    for (uint8_t i = 0; i < samples; i++) {
        sum += FSR_Read();
        HAL_Delay(5);
    }
    
    fsr_zero_offset = sum / samples;
}
