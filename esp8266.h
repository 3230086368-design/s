/**
  ******************************************************************************
  * @file           : esp8266.h
  * @brief          : ESP8266 WiFi模块驱动头文件
  *                   USART1接口，波特率115200
  ******************************************************************************
  */

#ifndef __ESP8266_H
#define __ESP8266_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"

typedef enum {
    ESP_OK = 0,
    ESP_ERROR,
    ESP_TIMEOUT
} ESP_Status_t;

ESP_Status_t ESP8266_Init(void);
ESP_Status_t ESP8266_Connect_WiFi(char *ssid, char *password);
ESP_Status_t ESP8266_Get_IP_Address(void);
ESP_Status_t ESP8266_Start_WebSocket_Server(uint16_t port);
ESP_Status_t ESP8266_Send_AT_Cmd(char *cmd, char *expected_resp, uint32_t timeout);
ESP_Status_t ESP8266_Send_Data(char *data);
void ESP8266_Clear_Buffer(void);

#ifdef __cplusplus
}
#endif

#endif
