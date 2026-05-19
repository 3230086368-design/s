/**
  ******************************************************************************
  * @file           : onenet.c
  * @brief          : OneNet平台通信实现
  ******************************************************************************
  */

#include "onenet.h"
#include "main.h"
#include <string.h>
#include <stdio.h>

#define MQTT_BUFFER_SIZE 512
static char mqtt_buffer[MQTT_BUFFER_SIZE];
static ONENET_Device_t *g_device = NULL;

extern UART_HandleTypeDef huart1;

/**
 * @brief 发送MQTT连接命令
 * @return ONENET_Status_t 操作结果
 */
static ONENET_Status_t ONENET_Send_MQTT_Connect(void) {
    char cmd[256];
    
    // 连接到OneNet MQTT服务器
    sprintf(cmd, "AT+CIPSTART=\"TCP\",\"%s\",%d\r\n", ONENET_SERVER, ONENET_PORT);
    if (ESP8266_Send_AT_Cmd(cmd, "OK", 5000) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    // 构建MQTT CONNECT消息
    char payload[128];
    sprintf(payload, "%s|%s|%s", g_device->client_id, g_device->username, g_device->password);
    
    // 发送MQTT CONNECT消息
    ONENET_Build_MQTT_Message("CONNECT", payload, mqtt_buffer, MQTT_BUFFER_SIZE);
    
    // 发送数据
    sprintf(cmd, "AT+CIPSEND=%d\r\n", strlen(mqtt_buffer));
    if (ESP8266_Send_AT_Cmd(cmd, ">", 2000) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    if (ESP8266_Send_Data(mqtt_buffer) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    return ONENET_OK;
}

/**
 * @brief 初始化OneNet设备信息
 * @param device 设备信息结构体
 * @return ONENET_Status_t 操作结果
 */
ONENET_Status_t ONENET_Init(ONENET_Device_t *device) {
    if (device == NULL) {
        return ONENET_ERROR;
    }
    
    g_device = device;
    return ONENET_OK;
}

/**
 * @brief 连接到OneNet平台
 * @return ONENET_Status_t 操作结果
 */
ONENET_Status_t ONENET_Connect(void) {
    if (g_device == NULL) {
        return ONENET_ERROR;
    }
    
    // 连接到WiFi
    // 注意：这里需要根据实际情况填写WiFi信息
    // char *ssid = "your_wifi_ssid";
    // char *password = "your_wifi_password";
    // if (ESP8266_Connect_WiFi(ssid, password) != ESP_OK) {
    //     return ONENET_ERROR;
    // }
    
    // 连接到OneNet MQTT服务器
    if (ONENET_Send_MQTT_Connect() != ONENET_OK) {
        return ONENET_ERROR;
    }
    
    return ONENET_OK;
}

/**
 * @brief 向OneNet平台发送数据
 * @param datastream_id 数据流ID
 * @param value 数据值
 * @return ONENET_Status_t 操作结果
 */
ONENET_Status_t ONENET_Send_Data(char *datastream_id, char *value) {
    char cmd[256];
    char topic[128];
    char payload[256];
    
    // 构建MQTT主题
    sprintf(topic, "$sys/%s/%s/thing/property/post", ONENET_PRODUCT_ID, g_device->client_id);
    
    // 构建JSON格式的payload
    sprintf(payload, "{\"%s\":%s}", datastream_id, value);
    
    // 构建MQTT消息
    ONENET_Build_MQTT_Message("PUBLISH", payload, mqtt_buffer, MQTT_BUFFER_SIZE);
    
    // 发送数据
    sprintf(cmd, "AT+CIPSEND=%d\r\n", strlen(mqtt_buffer));
    if (ESP8266_Send_AT_Cmd(cmd, ">", 2000) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    if (ESP8266_Send_Data(mqtt_buffer) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    return ONENET_OK;
}

/**
 * @brief 从OneNet平台接收数据
 * @param buffer 接收缓冲区
 * @param buffer_size 缓冲区大小
 * @return ONENET_Status_t 操作结果
 */
ONENET_Status_t ONENET_Receive_Data(char *buffer, uint16_t buffer_size) {
    // 清除缓冲区
    ESP8266_Clear_Buffer();
    
    // 等待接收数据
    if (ESP8266_Wait_For_Response("+IPD", 5000)) {
        // 复制接收到的数据
        strncpy(buffer, esp8266_rx_buffer, buffer_size - 1);
        buffer[buffer_size - 1] = '\0';
        return ONENET_OK;
    }
    
    return ONENET_TIMEOUT;
}

/**
 * @brief 断开与OneNet平台的连接
 * @return ONENET_Status_t 操作结果
 */
ONENET_Status_t ONENET_Disconnect(void) {
    // 发送MQTT DISCONNECT消息
    ONENET_Build_MQTT_Message("DISCONNECT", "", mqtt_buffer, MQTT_BUFFER_SIZE);
    
    char cmd[64];
    sprintf(cmd, "AT+CIPSEND=%d\r\n", strlen(mqtt_buffer));
    if (ESP8266_Send_AT_Cmd(cmd, ">", 2000) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    if (ESP8266_Send_Data(mqtt_buffer) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    // 关闭TCP连接
    if (ESP8266_Send_AT_Cmd("AT+CIPCLOSE\r\n", "OK", 2000) != ESP_OK) {
        return ONENET_ERROR;
    }
    
    return ONENET_OK;
}

/**
 * @brief 构建MQTT消息
 * @param type 消息类型
 * @param payload 消息负载
 * @param buffer 输出缓冲区
 * @param buffer_size 缓冲区大小
 */
void ONENET_Build_MQTT_Message(char *type, char *payload, char *buffer, uint16_t buffer_size) {
    if (strcmp(type, "CONNECT") == 0) {
        // 简化的MQTT CONNECT消息
        sprintf(buffer, "MQTT CONNECT: %s", payload);
    } else if (strcmp(type, "PUBLISH") == 0) {
        // 简化的MQTT PUBLISH消息
        sprintf(buffer, "MQTT PUBLISH: %s", payload);
    } else if (strcmp(type, "DISCONNECT") == 0) {
        // 简化的MQTT DISCONNECT消息
        sprintf(buffer, "MQTT DISCONNECT");
    }
}
