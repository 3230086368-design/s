/**
  ******************************************************************************
  * @file           : onenet.h
  * @brief          : OneNet平台通信头文件
  ******************************************************************************
  */

#ifndef __ONENET_H
#define __ONENET_H

#ifdef __cplusplus
extern "C" {
#endif

#include "stm32l1xx_hal.h"
#include "esp8266.h"

#define ONENET_SERVER "mqtt.heclouds.com"
#define ONENET_PORT 1883
#define ONENET_PRODUCT_ID "ankekdzcJc"
#define ONENET_API_KEY "EdN/ubNP5alzCy2dRX1VE83v0yE5eQ9fL5MPt/MVb9s="

#define MQTT_CLIENT_ID_MAX_LEN 64
#define MQTT_USERNAME_MAX_LEN 32
#define MQTT_PASSWORD_MAX_LEN 128

typedef enum {
    ONENET_OK = 0,
    ONENET_ERROR,
    ONENET_TIMEOUT
} ONENET_Status_t;

typedef struct {
    char client_id[MQTT_CLIENT_ID_MAX_LEN];
    char username[MQTT_USERNAME_MAX_LEN];
    char password[MQTT_PASSWORD_MAX_LEN];
} ONENET_Device_t;

// 初始化OneNet设备信息
ONENET_Status_t ONENET_Init(ONENET_Device_t *device);

// 连接到OneNet平台
ONENET_Status_t ONENET_Connect(void);

// 向OneNet平台发送数据
ONENET_Status_t ONENET_Send_Data(char *datastream_id, char *value);

// 从OneNet平台接收数据
ONENET_Status_t ONENET_Receive_Data(char *buffer, uint16_t buffer_size);

// 断开与OneNet平台的连接
ONENET_Status_t ONENET_Disconnect(void);

// 构建MQTT消息
void ONENET_Build_MQTT_Message(char *topic, char *payload, char *buffer, uint16_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif
