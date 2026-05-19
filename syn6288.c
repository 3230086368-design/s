/**
  ******************************************************************************
  * @file           : syn6288.c
  * @brief          : SYN6288语音合成芯片驱动实现
  ******************************************************************************
  */

#include "syn6288.h"
#include "main.h"
#include <string.h>

extern UART_HandleTypeDef huart2;

#define SYN6288_HEADER 0xFD
#define SYN6288_CMD_PLAY 0x01
#define SYN6288_CMD_STOP 0x02
#define SYN6288_CMD_STATE 0x21

static uint8_t syn_volume = 10;
static uint8_t syn_speed = 5;

void SYN6288_Init(void) {
    HAL_Delay(100);
}

static uint16_t SYN6288_Calc_Checksum(uint8_t *data, uint16_t len) {
    uint16_t checksum = 0;
    for (uint16_t i = 0; i < len; i++) {
        checksum += data[i];
    }
    return -checksum;
}

SYN_Status_t SYN6288_Speak(char *text) {
    uint8_t packet[256];
    uint16_t text_len = strlen(text);
    uint16_t packet_len = 5 + text_len;
    
    if (packet_len > sizeof(packet)) {
        return SYN_ERROR;
    }
    
    packet[0] = SYN6288_HEADER;
    packet[1] = packet_len >> 8;
    packet[2] = packet_len & 0xFF;
    packet[3] = SYN6288_CMD_PLAY;
    packet[4] = 0x00;
    packet[5] = syn_volume;
    packet[6] = syn_speed;
    
    memcpy(&packet[7], text, text_len);
    
    uint16_t checksum = SYN6288_Calc_Checksum(&packet[0], 7 + text_len);
    packet[7 + text_len] = checksum >> 8;
    packet[8 + text_len] = checksum & 0xFF;
    
    HAL_UART_Transmit(&huart2, packet, 9 + text_len, 1000);
    
    return SYN_OK;
}

SYN_Status_t SYN6288_Stop(void) {
    uint8_t packet[8] = {
        SYN6288_HEADER,
        0x00, 0x05,
        SYN6288_CMD_STOP,
        0x00, 0x00, 0x00, 0x00
    };
    
    HAL_UART_Transmit(&huart2, packet, 8, 1000);
    
    return SYN_OK;
}

void SYN6288_Set_Volume(uint8_t volume) {
    if (volume > 16) {
        volume = 16;
    }
    syn_volume = volume;
}

void SYN6288_Set_Speed(uint8_t speed) {
    if (speed > 10) {
        speed = 10;
    }
    syn_speed = speed;
}
