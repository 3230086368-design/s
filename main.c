#include "main.h"
#include "stm32l1xx.h"
#include "stm32l1xx_hal.h"
#include "stm32l1xx_hal_cortex.h"
#include "core_cm3.h"
#include "keypad.h"
#include "oled.h"
#include "esp8266.h"
#include "menu.h"
#include "syn6288.h"
#include "fsr.h"
#include "hc_sr501.h"
#include <stdio.h>
#include <string.h>

typedef enum {
    MODE_LOCAL = 0,
    MODE_REMOTE,
    MODE_SETTINGS
} SystemMode_t;

typedef enum {
    WIFI_DISCONNECTED = 0,
    WIFI_CONNECTING,
    WIFI_CONNECTED,
    WIFI_SERVER_READY
} WifiStatus_t;

#define MAX_INPUT_LENGTH     32
#define WIFI_RECONNECT_DELAY 5000
#define MAX_CLIENTS          2

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;
I2C_HandleTypeDef hi2c1;
ADC_HandleTypeDef hadc1;

SystemMode_t system_mode = MODE_LOCAL;
MenuState_t menu_state = MENU_MAIN;
WifiStatus_t wifi_status = WIFI_DISCONNECTED;

char input_buffer[MAX_INPUT_LENGTH] = {0};
uint8_t buffer_index = 0;
char wifi_ssid[32] = "iQOO 9";
char wifi_password[64] = "88888888";
uint8_t remote_control = 0;
char client_ip[16] = "0.0.0.0";
uint32_t last_wifi_check = 0;
uint32_t last_sensor_check = 0;
uint32_t last_voice_time = 0;
uint8_t oled_refresh = 1;
uint8_t motion_detected = 0;
uint16_t fsr_value = 0;
uint8_t fsr_level = 0;
uint8_t wifi_connecting_page_active = 0;
uint32_t wifi_connect_start_time = 0;

void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
static void MX_I2C1_Init(void);
static void MX_ADC1_Init(void);
void Process_Key(char key);
void Process_WiFi_Data(char* data);
void Update_Display(void);
void WiFi_Connection_Manager(void);
void Send_To_WiFi(char* data);
void Clear_Input_Buffer(void);
void System_Reset(void);
void Process_Sensors(void);
void Show_WiFi_Connecting_Page(void);
void Clear_WiFi_Connecting_Page(void);

int main(void) {
    char key;
    char wifi_rx_buffer[128];
    uint8_t wifi_rx_index = 0;

    HAL_Init();
    SystemClock_Config();
    MX_GPIO_Init();
    MX_USART1_UART_Init();
    MX_USART2_UART_Init();
    MX_ADC1_Init();
    MX_I2C1_Init();

    printf("\r\n=== System Start ===\r\n");

    OLED_Init();
#if OLED_DEBUG
    printf("[MAIN] OLED_Init returned, running I2C scan...\r\n");
    OLED_I2C_Scan();
#endif
    OLED_Clear();
    OLED_ShowString(0, 0, (uint8_t *)"STM32 System", 16, 0);
    OLED_ShowString(0, 2, (uint8_t *)"Initializing...", 12, 0);
    OLED_Refresh();
    HAL_Delay(1000);

    Keypad_Init();
    OLED_ShowString(0, 3, (uint8_t *)"Key: OK", 12, 0);
    OLED_Refresh();
    HAL_Delay(500);

    SYN6288_Init();
    SYN6288_Set_Volume(10);
    SYN6288_Speak("System ready");

    FSR_Init();
    FSR_Calibrate();

    HC_SR501_Init();

    Show_WiFi_Connecting_Page();

    if (ESP8266_Init() == ESP_OK) {
        wifi_status = WIFI_CONNECTING;
        ESP8266_Connect_WiFi(wifi_ssid, wifi_password);
    } else {
        wifi_status = WIFI_DISCONNECTED;
        Clear_WiFi_Connecting_Page();
    }

    printf("System running\r\n");

    while (1) {
        uint32_t current_time = HAL_GetTick();

        key = Keypad_Scan();
        if (key != KEY_NONE) {
            printf("Key: %c\r\n", key);
            Process_Key(key);
            oled_refresh = 1;
        }

        if (wifi_status >= WIFI_CONNECTING) {
            if (__HAL_UART_GET_FLAG(&huart1, UART_FLAG_RXNE)) {
                char rx_char;
                HAL_UART_Receive(&huart1, (uint8_t*)&rx_char, 1, 10);

                if (rx_char == '\n' || wifi_rx_index >= sizeof(wifi_rx_buffer) - 1) {
                    wifi_rx_buffer[wifi_rx_index] = '\0';
                    if (wifi_rx_index > 0) {
                        Process_WiFi_Data(wifi_rx_buffer);
                    }
                    wifi_rx_index = 0;
                } else {
                    wifi_rx_buffer[wifi_rx_index++] = rx_char;
                }
            }

            if (current_time - last_wifi_check > WIFI_RECONNECT_DELAY) {
                WiFi_Connection_Manager();
                last_wifi_check = current_time;
            }
        }

        switch (system_mode) {
            case MODE_LOCAL:
                break;
            case MODE_REMOTE:
                break;
            case MODE_SETTINGS:
                break;
        }

        if (current_time - last_sensor_check > 100) {
            Process_Sensors();
            last_sensor_check = current_time;
        }

        if (wifi_connecting_page_active) {
            if (current_time - wifi_connect_start_time > 15000) {
                printf("WiFi timeout\r\n");
                Clear_WiFi_Connecting_Page();
            }
        }

        if (oled_refresh) {
            Update_Display();
            oled_refresh = 0;
        }

        HAL_Delay(10);
    }
}

void Process_Key(char key) {
    if (wifi_connecting_page_active) {
        if (key == '*') {
            Clear_WiFi_Connecting_Page();
            printf("User skipped WiFi\r\n");
        }
        return;
    }
    if ((key >= '0' && key <= '9') || (key >= 'A' && key <= 'D') || key == '#') {
        if (buffer_index < MAX_INPUT_LENGTH - 1) {
            input_buffer[buffer_index++] = key;
            input_buffer[buffer_index] = '\0';

            if (wifi_status == WIFI_SERVER_READY && remote_control) {
                Send_To_WiFi(input_buffer);
            }
            printf("Key: %c, Input: %s\r\n", key, input_buffer);
        }
    }

    switch (menu_state) {
        case MENU_MAIN:
            switch (key) {
                case '*':
                    menu_state = MENU_SELECT;
                    break;
                case '#':
                    printf("Input: %s\r\n", input_buffer);
                    Clear_Input_Buffer();
                    break;
            }
            break;

        case MENU_SELECT:
            switch (key) {
                case '1':
                    menu_state = MENU_INPUT;
                    Clear_Input_Buffer();
                    break;
                case '2':
                    menu_state = MENU_WIFI_SETTINGS;
                    break;
                case '3':
                    menu_state = MENU_CONNECTION_STATUS;
                    break;
                case '4':
                    menu_state = MENU_SYSTEM_INFO;
                    break;
                case '*':
                    menu_state = MENU_MAIN;
                    break;
            }
            break;

        case MENU_INPUT:
            if (key == '*') {
                menu_state = MENU_SELECT;
            }
            break;

        case MENU_WIFI_SETTINGS:
            switch (key) {
                case '1':
                    wifi_status = WIFI_CONNECTING;
                    Show_WiFi_Connecting_Page();
                    ESP8266_Connect_WiFi(wifi_ssid, wifi_password);
                    break;
                case '2':
                    ESP8266_Get_IP_Address();
                    break;
                case '3':
                    ESP8266_Start_WebSocket_Server(81);
                    break;
                case '*':
                    menu_state = MENU_SELECT;
                    break;
            }
            break;

        default:
            if (key == '*') {
                menu_state = MENU_SELECT;
            }
            break;
    }
}

void Process_WiFi_Data(char* data) {
    printf("WiFi RX: %s\r\n", data);

    if (strstr(data, "+IPD") != NULL) {
        char* data_start = strchr(data, ':');
        if (data_start != NULL) {
            data_start++;

            if (strncmp(data_start, "REMOTE_ON", 9) == 0) {
                remote_control = 1;
                printf("Remote ON\r\n");
            } else if (strncmp(data_start, "REMOTE_OFF", 10) == 0) {
                remote_control = 0;
                printf("Remote OFF\r\n");
            } else if (strncmp(data_start, "CLEAR", 5) == 0) {
                Clear_Input_Buffer();
                printf("Cleared\r\n");
            } else {
                strncpy(input_buffer, data_start, MAX_INPUT_LENGTH - 1);
                buffer_index = strlen(input_buffer);
                printf("RX Data: %s\r\n", input_buffer);
            }

            oled_refresh = 1;
        }
    } else if (strstr(data, "CONNECT") != NULL) {
        printf("Client connected\r\n");
    } else if (strstr(data, "CLOSED") != NULL) {
        printf("Client closed\r\n");
        remote_control = 0;
    } else if (strstr(data, "WIFI CONNECTED") != NULL) {
        wifi_status = WIFI_CONNECTED;
        printf("WiFi connected\r\n");

        if (wifi_connecting_page_active) {
            OLED_Clear();
            OLED_ShowString(0, 0, (uint8_t *)"WiFi Connected", 16, 0);
            OLED_ShowString(0, 2, (uint8_t *)"Success!", 16, 0);
            OLED_Refresh();
        }

        HAL_Delay(1000);
        ESP8266_Get_IP_Address();
    } else if (strstr(data, "WIFI GOT IP") != NULL) {
        wifi_status = WIFI_CONNECTED;
        printf("Got IP\r\n");
    } else if (strstr(data, "+CIFSR") != NULL) {
        char* ip_start = strstr(data, "\"");
        if (ip_start) {
            ip_start++;
            char* ip_end = strchr(ip_start, '\"');
            if (ip_end) {
                int len = ip_end - ip_start;
                if (len < 16) {
                    strncpy(client_ip, ip_start, len);
                    client_ip[len] = '\0';
                    printf("IP: %s\r\n", client_ip);

                    if (ESP8266_Start_WebSocket_Server(81) == ESP_OK) {
                        wifi_status = WIFI_SERVER_READY;
                        printf("WebSocket server ready\r\n");

                        HAL_Delay(2000);
                        Clear_WiFi_Connecting_Page();
                    }
                }
            }
        }
    }
}

void Update_Display(void) {
    if (wifi_connecting_page_active) {
        return;
    }

    OLED_Clear();

    OLED_ShowString(0, 0, (uint8_t *)"M:", 12, 0);
    switch (system_mode) {
        case MODE_LOCAL: OLED_ShowString(12, 0, (uint8_t *)"Local", 12, 0); break;
        case MODE_REMOTE: OLED_ShowString(12, 0, (uint8_t *)"Remote", 12, 0); break;
        case MODE_SETTINGS: OLED_ShowString(12, 0, (uint8_t *)"Set", 12, 0); break;
    }

    OLED_ShowString(40, 0, (uint8_t *)"WiFi:", 12, 0);
    switch (wifi_status) {
        case WIFI_DISCONNECTED: OLED_ShowString(70, 0, (uint8_t *)"Off", 12, 0); break;
        case WIFI_CONNECTING: OLED_ShowString(70, 0, (uint8_t *)"Conn", 12, 0); break;
        case WIFI_CONNECTED: OLED_ShowString(70, 0, (uint8_t *)"Link", 12, 0); break;
        case WIFI_SERVER_READY: OLED_ShowString(70, 0, (uint8_t *)"Rdy", 12, 0); break;
    }

    OLED_ShowString(0, 1, (uint8_t *)"Menu:", 12, 0);
    switch (menu_state) {
        case MENU_MAIN: OLED_ShowString(30, 1, (uint8_t *)"Main", 12, 0); break;
        case MENU_SELECT: OLED_ShowString(30, 1, (uint8_t *)"Select", 12, 0); break;
        case MENU_INPUT: OLED_ShowString(30, 1, (uint8_t *)"Input", 12, 0); break;
        case MENU_WIFI_SETTINGS: OLED_ShowString(30, 1, (uint8_t *)"WiFi Set", 12, 0); break;
        case MENU_CONNECTION_STATUS: OLED_ShowString(30, 1, (uint8_t *)"Conn Sts", 12, 0); break;
        case MENU_SYSTEM_INFO: OLED_ShowString(30, 1, (uint8_t *)"Sys Info", 12, 0); break;
    }

    OLED_ShowString(0, 2, (uint8_t *)"Input:", 12, 0);
    if (strlen(input_buffer) > 0) {
        int start_idx = buffer_index > 10 ? buffer_index - 10 : 0;
        OLED_ShowString(30, 2, (uint8_t *)&input_buffer[start_idx], 12, 0);
    }

    OLED_ShowString(0, 3, (uint8_t *)"Ctrl:", 12, 0);
    OLED_ShowString(30, 3, remote_control ? (uint8_t *)"Remote" : (uint8_t *)"Local", 12, 0);

    OLED_ShowString(0, 4, (uint8_t *)"Motion:", 12, 0);
    OLED_ShowString(30, 4, motion_detected ? (uint8_t *)"have" : (uint8_t *)"none", 12, 0);

    OLED_ShowString(60, 4, (uint8_t *)"Pwr:", 12, 0);
    char pressure_str[4];
    sprintf(pressure_str, "%d", fsr_level);
    OLED_ShowString(90, 4, (uint8_t *)pressure_str, 12, 0);

    OLED_ShowString(0, 5, (uint8_t *)"Tip:", 12, 0);
    switch (menu_state) {
        case MENU_MAIN:
            OLED_ShowString(30, 5, (uint8_t *)"*Menu #Clear", 12, 0);
            break;
        case MENU_SELECT:
            OLED_ShowString(30, 5, (uint8_t *)"1:In 2:WiFi", 12, 0);
            break;
        case MENU_INPUT:
            OLED_ShowString(30, 5, (uint8_t *)"Input O:Exit", 12, 0);
            break;
        case MENU_WIFI_SETTINGS:
            OLED_ShowString(30, 5, (uint8_t *)"1:Conn 2:IP", 12, 0);
            break;
        default:
            OLED_ShowString(30, 5, (uint8_t *)"E:Err", 12, 0);
            break;
    }
    OLED_Refresh();
}

void WiFi_Connection_Manager(void) {
    static uint8_t reconnect_attempts = 0;

    if (wifi_status == WIFI_DISCONNECTED) {
        printf("Try WiFi... (%d)\r\n", reconnect_attempts + 1);
        OLED_ShowString(0, 5, (uint8_t *)"Connecting WiFi...", 12, 0);
        OLED_Refresh();

        if (ESP8266_Connect_WiFi(wifi_ssid, wifi_password) == ESP_OK) {
            wifi_status = WIFI_CONNECTING;
            reconnect_attempts = 0;
            printf("WiFi OK\r\n");
        } else {
            reconnect_attempts++;
            if (reconnect_attempts > 5) {
                printf("WiFi fail, stop retry\r\n");
                reconnect_attempts = 0;
            }
        }
    } else if (wifi_status == WIFI_CONNECTED) {
        ESP8266_Get_IP_Address();
    }
}

void Send_To_WiFi(char* data) {
    char send_cmd[64];

    if (wifi_status != WIFI_SERVER_READY) {
        printf("WebSocket not ready\r\n");
        return;
    }

    sprintf(send_cmd, "AT+CIPSEND=0,%d\r\n", strlen(data));

    if (ESP8266_Send_AT_Cmd(send_cmd, ">", 1000) == ESP_OK) {
        HAL_Delay(100);
        ESP8266_Send_Data(data);
        printf("Send: %s\r\n", data);
    } else {
        printf("Send fail\r\n");
    }
}

void Clear_Input_Buffer(void) {
    memset(input_buffer, 0, sizeof(input_buffer));
    buffer_index = 0;
    oled_refresh = 1;
}

void System_Reset(void) {
    printf("System reset...\r\n");
    HAL_Delay(1000);
    NVIC_SystemReset();
}

void SystemClock_Config(void) {
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

    RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE|RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSEState = RCC_HSE_ON;
    RCC_OscInitStruct.HSIState = RCC_HSI_ON;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
    RCC_OscInitStruct.PLL.PLLMUL = RCC_PLL_MUL6;
    RCC_OscInitStruct.PLL.PLLDIV = RCC_PLL_DIV3;
    if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK) {
        Error_Handler();
    }

    RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                                |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
    RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;

    if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART1_UART_Init(void) {
    huart1.Instance = USART1;
    huart1.Init.BaudRate = 115200;
    huart1.Init.WordLength = UART_WORDLENGTH_8B;
    huart1.Init.StopBits = UART_STOPBITS_1;
    huart1.Init.Parity = UART_PARITY_NONE;
    huart1.Init.Mode = UART_MODE_TX_RX;
    huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart1.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_USART2_UART_Init(void) {
    huart2.Instance = USART2;
    huart2.Init.BaudRate = 9600;
    huart2.Init.WordLength = UART_WORDLENGTH_8B;
    huart2.Init.StopBits = UART_STOPBITS_1;
    huart2.Init.Parity = UART_PARITY_NONE;
    huart2.Init.Mode = UART_MODE_TX_RX;
    huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
    huart2.Init.OverSampling = UART_OVERSAMPLING_16;

    if (HAL_UART_Init(&huart2) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_I2C1_Init(void) {
    hi2c1.Instance = I2C1;
    hi2c1.Init.ClockSpeed = 100000;
    hi2c1.Init.DutyCycle = I2C_DUTYCYCLE_2;
    hi2c1.Init.OwnAddress1 = 0;
    hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
    hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
    hi2c1.Init.OwnAddress2 = 0;
    hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
    hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;

    if (HAL_I2C_Init(&hi2c1) != HAL_OK) {
        Error_Handler();
    }
}

static void MX_GPIO_Init(void) {
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();

    GPIO_InitStruct.Pin = GPIO_PIN_0;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_1;
    GPIO_InitStruct.Mode = GPIO_MODE_ANALOG;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_4 | GPIO_PIN_5 | GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_6 | GPIO_PIN_7;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_OD;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_9;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_10;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_2;
    GPIO_InitStruct.Mode = GPIO_MODE_AF_PP;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_HIGH;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

    GPIO_InitStruct.Pin = GPIO_PIN_3;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

static void MX_ADC1_Init(void) {
    ADC_ChannelConfTypeDef sConfig = {0};

    hadc1.Instance = ADC1;
    hadc1.Init.ClockPrescaler = ADC_CLOCK_ASYNC_DIV4;
    hadc1.Init.Resolution = ADC_RESOLUTION_12B;
    hadc1.Init.ScanConvMode = DISABLE;
    hadc1.Init.ContinuousConvMode = DISABLE;
    hadc1.Init.DiscontinuousConvMode = DISABLE;
    hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
    hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
    hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
    hadc1.Init.NbrOfConversion = 1;
    hadc1.Init.DMAContinuousRequests = DISABLE;
    hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
    hadc1.Init.LowPowerAutoWait = DISABLE;
    hadc1.Init.LowPowerAutoPowerOff = DISABLE;

    if (HAL_ADC_Init(&hadc1) != HAL_OK) {
        Error_Handler();
    }

    sConfig.Channel = ADC_CHANNEL_1;
    sConfig.Rank = ADC_REGULAR_RANK_1;
    sConfig.SamplingTime = ADC_SAMPLETIME_48CYCLES;

    if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK) {
        Error_Handler();
    }
}

#ifdef __GNUC__
#define PUTCHAR_PROTOTYPE int __io_putchar(int ch)
#else
#define PUTCHAR_PROTOTYPE int fputc(int ch, FILE *f)
#endif

PUTCHAR_PROTOTYPE {
    HAL_UART_Transmit(&huart2, (uint8_t*)&ch, 1, HAL_MAX_DELAY);
    return ch;
}

void Error_Handler(void) {
    while (1) {
    }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t* file, uint32_t line) {
    printf("Error: file %s, line %lu\r\n", file, line);
    while (1);
}
#endif

void Process_Sensors(void) {
    static uint8_t last_motion = 0;
    static uint8_t last_fsr_level = 0;
    uint32_t current_time = HAL_GetTick();

    fsr_value = FSR_Read();
    fsr_level = FSR_Get_Pressure_Level();
    motion_detected = HC_SR501_Is_Motion_Detected();

    if (motion_detected && !last_motion) {
        printf("Motion detected\r\n");
        oled_refresh = 1;

        if (current_time - last_voice_time > 5000) {
            SYN6288_Speak("Motion detected");
            last_voice_time = current_time;
        }
    }

    if (fsr_level != last_fsr_level && fsr_level > 0) {
        printf("Pressure: %d\r\n", fsr_level);
        oled_refresh = 1;

        if (current_time - last_voice_time > 5000) {
            if (fsr_level == 1) {
                SYN6288_Speak("Low pressure");
            } else if (fsr_level == 2) {
                SYN6288_Speak("Medium pressure");
            } else if (fsr_level == 3) {
                SYN6288_Speak("High power");
            }
            last_voice_time = current_time;
        }
    }

    last_motion = motion_detected;
    last_fsr_level = fsr_level;
}

void Show_WiFi_Connecting_Page(void) {
    OLED_Clear();
    OLED_ShowString(0, 0, (uint8_t *)"Connecting to", 16, 0);
    OLED_ShowString(0, 2, (uint8_t *)wifi_ssid, 16, 0);
    OLED_ShowString(0, 4, (uint8_t *)"Please wait...", 12, 0);
    OLED_ShowString(0, 5, (uint8_t *)"*:Skip", 12, 0);
    OLED_Refresh();
    wifi_connecting_page_active = 1;
    wifi_connect_start_time = HAL_GetTick();
}

void Clear_WiFi_Connecting_Page(void) {
    if (wifi_connecting_page_active) {
        wifi_connecting_page_active = 0;
        oled_refresh = 1;
    }
}

/***** (C) COPYRIGHT STMicroelectronics ***** END OF FILE *****/
