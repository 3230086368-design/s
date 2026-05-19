/**
  ******************************************************************************
  * @file           : menu.h
  * @brief          : 菜单系统头文件
  ******************************************************************************
  */

#ifndef __MENU_H
#define __MENU_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"

typedef enum {
    MENU_MAIN = 0,
    MENU_SELECT,
    MENU_INPUT,
    MENU_WIFI_SETTINGS,
    MENU_CONNECTION_STATUS,
    MENU_SYSTEM_INFO
} MenuState_t;

void Menu_Init(void);
MenuState_t Menu_Get_State(void);
void Menu_Set_State(MenuState_t state);
void Menu_Process(char key);

#ifdef __cplusplus
}
#endif

#endif
