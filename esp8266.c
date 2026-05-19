/**
  ******************************************************************************
  * @file           : esp8266.c
  * @brief          : ESP8266 WiFi模块驱动实现
  ******************************************************************************
  */

#include "esp8266.h"
#include "main.h"
#include <string.h>
#include <stdio.h>

extern UART_HandleTypeDef huart1;

#define ESP8266_RX_BUFFER_SIZE 256
static char esp8266_rx_buffer[ESP8266_RX_BUFFER_SIZE];
static uint16_t esp8266_rx_index = 0;

void ESP8266_Clear_Buffer(void) {
    memset(esp8266_rx_buffer, 0, sizeof(esp8266_rx_buffer));
    esp8266_rx_index = 0;
}

static void ESP8266_Send_String(char *str) {
    HAL_UART_Transmit(&huart1, (uint8_t*)str, strlen(str), 1000);
}

static uint8_t ESP8266_Wait_For_Response(char *expected, uint32_t timeout) {
    uint32_t start_time = HAL_GetTick();
    char rx_char;
    
    while ((HAL_GetTick() - start_time) < timeout) {
        if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE)) {
            HAL_UART_Receive(&huart1, (uint8_t*)&rx_char, 1, 10);
            
            if (esp8266_rx_index < ESP8266_RX_BUFFER_SIZE - 1) {
                esp8266_rx_buffer[esp8266_rx_index++] = rx_char;
                esp8266_rx_buffer[esp8266_rx_index] = '\0';
            }
            
            if (strstr(esp8266_rx_buffer, expected) != NULL) {
                return 1;
            }
            
            if (strstr(esp8266_rx_buffer, "ERROR") != NULL) {
                return 0;
            }
        }
    }
    
    return 0;
}

ESP_Status_t ESP8266_Send_AT_Cmd(char *cmd, char *expected_resp, uint32_t timeout) {
    ESP8266_Clear_Buffer();
    ESP8266_Send_String(cmd);
    
    if (ESP8266_Wait_For_Response(expected_resp, timeout)) {
        return ESP_OK;
    }
    
    return ESP_ERROR;
}

ESP_Status_t ESP8266_Init(void) {
    HAL_Delay(1000);
    
    if (ESP8266_Send_AT_Cmd("AT\r\n", "OK", 1000) != ESP_OK) {
        return ESP_ERROR;
    }
    
    if (ESP8266_Send_AT_Cmd("ATE0\r\n", "OK", 1000) != ESP_OK) {
        return ESP_ERROR;
    }
    
    if (ESP8266_Send_AT_Cmd("AT+CWMODE=1\r\n", "OK", 1000) != ESP_OK) {
        return ESP_ERROR;
    }
    
    if (ESP8266_Send_AT_Cmd("AT+CIPMUX=1\r\n", "OK", 1000) != ESP_OK) {
        return ESP_ERROR;
    }
    
    return ESP_OK;
}

ESP_Status_t ESP8266_Connect_WiFi(char *ssid, char *password) {
    char cmd[128];
    sprintf(cmd, "AT+CWJAP=\"%s\",\"%s\"\r\n", ssid, password);
    
    return ESP8266_Send_AT_Cmd(cmd, "OK", 15000);
}

ESP_Status_t ESP8266_Get_IP_Address(void) {
    return ESP8266_Send_AT_Cmd("AT+CIFSR\r\n", "OK", 2000);
}

ESP_Status_t ESP8266_Start_WebSocket_Server(uint16_t port) {
    char cmd[64];
    
    sprintf(cmd, "AT+CIPSERVER=1,%d\r\n", port);
    if (ESP8266_Send_AT_Cmd(cmd, "OK", 2000) != ESP_OK) {
        return ESP_ERROR;
    }
    
    sprintf(cmd, "AT+CIPSTO=0\r\n");
    if (ESP8266_Send_AT_Cmd(cmd, "OK", 1000) != ESP_OK) {
        return ESP_ERROR;
    }
    
    return ESP_OK;
}

ESP_Status_t ESP8266_Send_Data(char *data) {
    ESP8266_Send_String(data);
    HAL_Delay(50);
    
    if (ESP8266_Wait_For_Response("SEND OK", 2000)) {
        return ESP_OK;
    }
    
    return ESP_ERROR;
}
