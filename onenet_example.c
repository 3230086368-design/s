/**
  ******************************************************************************
  * @file           : onenet_example.c
  * @brief          : OneNet平台通信示例
  ******************************************************************************
  */

#include "onenet.h"
#include "esp8266.h"
#include "main.h"
#include <stdio.h>

/**
 * @brief OneNet平台通信示例
 * @return void
 */
void ONENET_Example(void) {
    ONENET_Device_t device;
    char buffer[256];
    
    // 1. 初始化ESP8266模块
    printf("Initializing ESP8266...\r\n");
    if (ESP8266_Init() != ESP_OK) {
        printf("ESP8266 initialization failed!\r\n");
        return;
    }
    printf("ESP8266 initialized successfully!\r\n");
    
    // 2. 连接WiFi
    // 注意：这里需要根据实际情况填写WiFi信息
    char *ssid = "your_wifi_ssid";  // WiFi名称
    char *password = "your_wifi_password";  // WiFi密码
    printf("Connecting to WiFi: %s...\r\n", ssid);
    if (ESP8266_Connect_WiFi(ssid, password) != ESP_OK) {
        printf("WiFi connection failed!\r\n");
        return;
    }
    printf("WiFi connected successfully!\r\n");
    
    // 3. 获取IP地址
    if (ESP8266_Get_IP_Address() != ESP_OK) {
        printf("Failed to get IP address!\r\n");
        return;
    }
    printf("IP address obtained!\r\n");
    
    // 4. 初始化OneNet设备信息
    // 注意：这里需要根据实际设备填写
    strcpy(device.client_id, "your_device_id");  // 设备ID
    strcpy(device.username, ONENET_PRODUCT_ID);  // 产品ID
    strcpy(device.password, ONENET_API_KEY);  // API Key
    
    if (ONENET_Init(&device) != ONENET_OK) {
        printf("OneNet initialization failed!\r\n");
        return;
    }
    printf("OneNet initialized successfully!\r\n");
    
    // 5. 连接到OneNet平台
    printf("Connecting to OneNet platform...\r\n");
    if (ONENET_Connect() != ONENET_OK) {
        printf("OneNet connection failed!\r\n");
        return;
    }
    printf("Connected to OneNet platform!\r\n");
    
    // 6. 发送测试数据
    printf("Sending test data...\r\n");
    
    // 发送温度数据
    if (ONENET_Send_Data("temperature", "25.5") == ONENET_OK) {
        printf("Temperature data sent successfully!\r\n");
    } else {
        printf("Failed to send temperature data!\r\n");
    }
    
    HAL_Delay(1000);
    
    // 发送湿度数据
    if (ONENET_Send_Data("humidity", "60.0") == ONENET_OK) {
        printf("Humidity data sent successfully!\r\n");
    } else {
        printf("Failed to send humidity data!\r\n");
    }
    
    HAL_Delay(1000);
    
    // 7. 接收数据
    printf("Receiving data from OneNet...\r\n");
    if (ONENET_Receive_Data(buffer, sizeof(buffer)) == ONENET_OK) {
        printf("Received data: %s\r\n", buffer);
    } else {
        printf("No data received or timeout!\r\n");
    }
    
    // 8. 断开连接
    printf("Disconnecting from OneNet...\r\n");
    if (ONENET_Disconnect() == ONENET_OK) {
        printf("Disconnected from OneNet successfully!\r\n");
    } else {
        printf("Failed to disconnect from OneNet!\r\n");
    }
}
