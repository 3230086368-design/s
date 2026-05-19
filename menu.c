/**
  ******************************************************************************
  * @file           : menu.c
  * @brief          : 菜单系统实现
  ******************************************************************************
  */

#include "menu.h"
#include "main.h"

static MenuState_t current_state = MENU_MAIN;

void Menu_Init(void) {
    current_state = MENU_MAIN;
}

MenuState_t Menu_Get_State(void) {
    return current_state;
}

void Menu_Set_State(MenuState_t state) {
    current_state = state;
}

void Menu_Process(char key) {
    switch (current_state) {
        case MENU_MAIN:
            switch (key) {
                case 'M':
                    current_state = MENU_SELECT;
                    break;
                default:
                    break;
            }
            break;
            
        case MENU_SELECT:
            switch (key) {
                case '1':
                    current_state = MENU_INPUT;
                    break;
                case '2':
                    current_state = MENU_WIFI_SETTINGS;
                    break;
                case '3':
                    current_state = MENU_CONNECTION_STATUS;
                    break;
                case '4':
                    current_state = MENU_SYSTEM_INFO;
                    break;
                case 'E':
                    current_state = MENU_MAIN;
                    break;
                default:
                    break;
            }
            break;
            
        case MENU_INPUT:
            if (key == 'E') {
                current_state = MENU_SELECT;
            }
            break;
            
        case MENU_WIFI_SETTINGS:
            if (key == 'E') {
                current_state = MENU_SELECT;
            }
            break;
            
        case MENU_CONNECTION_STATUS:
            if (key == 'E') {
                current_state = MENU_SELECT;
            }
            break;
            
        case MENU_SYSTEM_INFO:
            if (key == 'E') {
                current_state = MENU_SELECT;
            }
            break;
            
        default:
            if (key == 'E') {
                current_state = MENU_SELECT;
            }
            break;
    }
}
