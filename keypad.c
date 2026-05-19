/**
  ******************************************************************************
  * @file           : keypad.c
  * @brief          : 矩阵键盘驱动实现
  *                   4x4矩阵键盘，PA4-PA7为行，PB0-PB3为列
  ******************************************************************************
  */

#include "keypad.h"
#include "main.h"

static const char key_map[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

void Keypad_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    
    GPIO_InitStruct.Pin = ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
    
    GPIO_InitStruct.Pin = COL1_PIN | COL2_PIN | COL3_PIN | COL4_PIN;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);
}

char Keypad_Scan(void) {
    char key = KEY_NONE;
    
    for (int row = 0; row < 4; row++) {
        HAL_GPIO_WritePin(GPIOA, ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN, GPIO_PIN_RESET);
        
        switch (row) {
            case 0: HAL_GPIO_WritePin(GPIOA, ROW1_PIN, GPIO_PIN_SET); break;
            case 1: HAL_GPIO_WritePin(GPIOA, ROW2_PIN, GPIO_PIN_SET); break;
            case 2: HAL_GPIO_WritePin(GPIOA, ROW3_PIN, GPIO_PIN_SET); break;
            case 3: HAL_GPIO_WritePin(GPIOA, ROW4_PIN, GPIO_PIN_SET); break;
        }
        
        HAL_Delay(1);
        
        if (HAL_GPIO_ReadPin(GPIOB, COL1_PIN) == GPIO_PIN_SET) {
            key = key_map[row][0];
        } else if (HAL_GPIO_ReadPin(GPIOB, COL2_PIN) == GPIO_PIN_SET) {
            key = key_map[row][1];
        } else if (HAL_GPIO_ReadPin(GPIOB, COL3_PIN) == GPIO_PIN_SET) {
            key = key_map[row][2];
        } else if (HAL_GPIO_ReadPin(GPIOB, COL4_PIN) == GPIO_PIN_SET) {
            key = key_map[row][3];
        }
        
        if (key != KEY_NONE) {
            while (HAL_GPIO_ReadPin(GPIOB, COL1_PIN) == GPIO_PIN_SET ||
                   HAL_GPIO_ReadPin(GPIOB, COL2_PIN) == GPIO_PIN_SET ||
                   HAL_GPIO_ReadPin(GPIOB, COL3_PIN) == GPIO_PIN_SET ||
                   HAL_GPIO_ReadPin(GPIOB, COL4_PIN) == GPIO_PIN_SET) {
                HAL_Delay(10);
            }
            break;
        }
    }
    
    HAL_GPIO_WritePin(GPIOA, ROW1_PIN | ROW2_PIN | ROW3_PIN | ROW4_PIN, GPIO_PIN_RESET);
    
    return key;
}
