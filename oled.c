#include "oled.h"
#include "oledfont.h"
#include "main.h"
#include "i2c.h"
#include <stdio.h>

/*****************               ******************
STM32L151C8T6
* OLED显示驱动 - 硬件I2C版本 (参考STM32L151C8T6基础例程)
* 接口: I2C1 (PB6 SCL, PB7 SDA)
* OLED: SSD1306 128x64, 地址 0x78
**********************BEGIN***********************/

#define OLED_ADDRESS    0x78

uint8_t OLED_GRAM[144][8];

static void WriteCmd(unsigned char cmd)
{
    HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS, 0x00, I2C_MEMADD_SIZE_8BIT, &cmd, 1, 100);
}

static void WriteDat(unsigned char dat)
{
    HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS, 0x40, I2C_MEMADD_SIZE_8BIT, &dat, 1, 100);
}

void OLED_ColorTurn(uint8_t i)
{
    if (i == 0)
        OLED_WR_Byte(0xA6, OLED_CMD);
    if (i == 1)
        OLED_WR_Byte(0xA7, OLED_CMD);
}

void OLED_DisplayTurn(uint8_t i)
{
    if (i == 0) {
        OLED_WR_Byte(0xC8, OLED_CMD);
        OLED_WR_Byte(0xA1, OLED_CMD);
    }
    if (i == 1) {
        OLED_WR_Byte(0xC0, OLED_CMD);
        OLED_WR_Byte(0xA0, OLED_CMD);
    }
}

uint8_t OLED_WR_Byte(uint8_t dat, uint8_t mode)
{
    uint8_t addr = (mode == OLED_DATA) ? 0x40 : 0x00;
    HAL_StatusTypeDef status;
    status = HAL_I2C_Mem_Write(&hi2c1, OLED_ADDRESS, addr,
                                I2C_MEMADD_SIZE_8BIT, &dat, 1, 100);
#if OLED_DEBUG
    if (status != HAL_OK)
        printf("  [OLED NACK] dat=0x%02X mode=%d\r\n", dat, mode);
#endif
    return (status == HAL_OK) ? 0 : 1;
}

void OLED_DisPlay_On(void)
{
    WriteCmd(0x8D);
    WriteCmd(0x14);
    WriteCmd(0xAF);
}

void OLED_DisPlay_Off(void)
{
    WriteCmd(0x8D);
    WriteCmd(0x10);
    WriteCmd(0xAE);
}

void OLED_Refresh(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++) {
        WriteCmd(0xB0 + i);
        WriteCmd(0x00);
        WriteCmd(0x10);
        for (n = 0; n < 128; n++) {
            WriteDat(OLED_GRAM[n][i]);
        }
    }
}

void OLED_Clear(void)
{
    uint8_t i, n;
    for (i = 0; i < 8; i++) {
        for (n = 0; n < 128; n++) {
            OLED_GRAM[n][i] = 0;
        }
    }
}

void OLED_Fill(unsigned char fill_Data)
{
    uint8_t m, n;
    for (m = 0; m < 8; m++) {
        WriteCmd(0xB0 + m);
        WriteCmd(0x00);
        WriteCmd(0x10);
        for (n = 0; n < 128; n++) {
            WriteDat(fill_Data);
        }
    }
}

void OLED_CLS(void)
{
    OLED_Fill(0x00);
}

void OLED_ON(void)
{
    WriteCmd(0x8D);
    WriteCmd(0x14);
    WriteCmd(0xAF);
}

void OLED_OFF(void)
{
    WriteCmd(0x8D);
    WriteCmd(0x10);
    WriteCmd(0xAE);
}

void OLED_DrawPoint(uint8_t x, uint8_t y, uint8_t t)
{
    uint8_t i, m, n;
    i = y / 8;
    m = y % 8;
    n = 1 << m;
    if (t)
        OLED_GRAM[x][i] |= n;
    else {
        OLED_GRAM[x][i] = ~OLED_GRAM[x][i];
        OLED_GRAM[x][i] |= n;
        OLED_GRAM[x][i] = ~OLED_GRAM[x][i];
    }
}

void OLED_DrawLine(uint8_t x1, uint8_t y1, uint8_t x2, uint8_t y2, uint8_t mode)
{
    uint16_t t;
    int xerr = 0, yerr = 0, delta_x, delta_y, distance;
    int incx, incy, uRow, uCol;
    delta_x = x2 - x1;
    delta_y = y2 - y1;
    uRow = x1;
    uCol = y1;
    if (delta_x > 0) incx = 1;
    else if (delta_x == 0) incx = 0;
    else { incx = -1; delta_x = -delta_x; }
    if (delta_y > 0) incy = 1;
    else if (delta_y == 0) incy = 0;
    else { incy = -1; delta_y = -delta_y; }
    if (delta_x > delta_y) distance = delta_x;
    else distance = delta_y;
    for (t = 0; t < distance + 1; t++) {
        OLED_DrawPoint(uRow, uCol, mode);
        xerr += delta_x;
        yerr += delta_y;
        if (xerr > distance) {
            xerr -= distance;
            uRow += incx;
        }
        if (yerr > distance) {
            yerr -= distance;
            uCol += incy;
        }
    }
}

void OLED_DrawCircle(uint8_t x, uint8_t y, uint8_t r)
{
    int a, b, num;
    a = 0;
    b = r;
    while (2 * b * b >= r * r) {
        OLED_DrawPoint(x + a, y - b, 1);
        OLED_DrawPoint(x - a, y - b, 1);
        OLED_DrawPoint(x - a, y + b, 1);
        OLED_DrawPoint(x + a, y + b, 1);
        OLED_DrawPoint(x + b, y + a, 1);
        OLED_DrawPoint(x + b, y - a, 1);
        OLED_DrawPoint(x - b, y - a, 1);
        OLED_DrawPoint(x - b, y + a, 1);
        a++;
        num = (a * a + b * b) - r * r;
        if (num > 0) {
            b--;
            a--;
        }
    }
}

void OLED_ShowChar(uint8_t x, uint8_t y, uint8_t chr, uint8_t size1, uint8_t mode)
{
    uint8_t i, m, temp, size2, chr1;
    uint8_t x0 = x, y0 = y;
    if (size1 == 8) size2 = 6;
    else size2 = (size1 / 8 + ((size1 % 8) ? 1 : 0)) * (size1 / 2);
    chr1 = chr - ' ';
    for (i = 0; i < size2; i++) {
        if (size1 == 8) temp = asc2_0806[chr1][i];
        else if (size1 == 12) temp = asc2_1206[chr1][i];
        else if (size1 == 16) temp = asc2_1608[chr1][i];
        else if (size1 == 24) temp = asc2_2412[chr1][i];
        else return;
        for (m = 0; m < 8; m++) {
            if (temp & 0x01) OLED_DrawPoint(x, y, mode);
            else OLED_DrawPoint(x, y, !mode);
            temp >>= 1;
            y++;
        }
        x++;
        if ((size1 != 8) && ((x - x0) == size1 / 2)) {
            x = x0; y0 = y0 + 8;
        }
        y = y0;
    }
}

void OLED_ShowString(uint8_t x, uint8_t y, uint8_t *chr, uint8_t size1, uint8_t mode)
{
    while ((*chr >= ' ') && (*chr <= '~')) {
        OLED_ShowChar(x, y, *chr, size1, mode);
        if (size1 == 8) x += 6;
        else x += size1 / 2;
        chr++;
    }
}

uint32_t OLED_Pow(uint8_t m, uint8_t n)
{
    uint32_t result = 1;
    while (n--) result *= m;
    return result;
}

void OLED_ShowNum(uint8_t x, uint8_t y, uint32_t num, uint8_t len, uint8_t size1, uint8_t mode)
{
    uint8_t t, temp, m = 0;
    if (size1 == 8) m = 2;
    for (t = 0; t < len; t++) {
        temp = (num / OLED_Pow(10, len - t - 1)) % 10;
        if (temp == 0)
            OLED_ShowChar(x + (size1 / 2 + m) * t, y, '0', size1, mode);
        else
            OLED_ShowChar(x + (size1 / 2 + m) * t, y, temp + '0', size1, mode);
    }
}

void OLED_ShowChinese(uint8_t x, uint8_t y, uint8_t num, uint8_t size1, uint8_t mode)
{
    uint8_t m, temp;
    uint8_t x0 = x, y0 = y;
    uint16_t i, size3 = (size1 / 8 + ((size1 % 8) ? 1 : 0)) * size1;
    for (i = 0; i < size3; i++) {
        if (size1 == 16) temp = Hzk1[num][i];
        else if (size1 == 24) temp = Hzk2[num][i];
        else if (size1 == 32) temp = Hzk3[num][i];
        else if (size1 == 64) temp = Hzk4[num][i];
        else return;
        for (m = 0; m < 8; m++) {
            if (temp & 0x01) OLED_DrawPoint(x, y, mode);
            else OLED_DrawPoint(x, y, !mode);
            temp >>= 1;
            y++;
        }
        x++;
        if ((x - x0) == size1) {
            x = x0; y0 = y0 + 8;
        }
        y = y0;
    }
}

void OLED_ScrollDisplay(uint8_t num, uint8_t space, uint8_t mode)
{
    uint8_t i, n, t = 0, m = 0, r;
    while (1) {
        if (m == 0) {
            OLED_ShowChinese(128, 24, t, 16, mode);
            t++;
        }
        if (t == num) {
            for (r = 0; r < 16 * space; r++) {
                for (i = 1; i < 144; i++)
                    for (n = 0; n < 8; n++)
                        OLED_GRAM[i - 1][n] = OLED_GRAM[i][n];
                OLED_Refresh();
            }
            t = 0;
        }
        m++;
        if (m == 16) m = 0;
        for (i = 1; i < 144; i++)
            for (n = 0; n < 8; n++)
                OLED_GRAM[i - 1][n] = OLED_GRAM[i][n];
        OLED_Refresh();
    }
}

void OLED_ShowPicture(uint8_t x, uint8_t y, uint8_t sizex, uint8_t sizey, uint8_t BMP[], uint8_t mode)
{
    uint16_t j = 0;
    uint8_t i, n, temp, m;
    uint8_t x0 = x, y0 = y;
    sizey = sizey / 8 + ((sizey % 8) ? 1 : 0);
    for (n = 0; n < sizey; n++) {
        for (i = 0; i < sizex; i++) {
            temp = BMP[j];
            j++;
            for (m = 0; m < 8; m++) {
                if (temp & 0x01) OLED_DrawPoint(x, y, mode);
                else OLED_DrawPoint(x, y, !mode);
                temp >>= 1;
                y++;
            }
            x++;
            if ((x - x0) == sizex) {
                x = x0;
                y0 = y0 + 8;
            }
            y = y0;
        }
    }
    OLED_Refresh();
}

void OLED_ShowStr(unsigned char x, unsigned char y, unsigned char ch[], unsigned char TextSize)
{
    unsigned char c = 0, i = 0, j = 0;
    switch (TextSize) {
    case 1:
        while (ch[j] != '\0') {
            c = ch[j] - 32;
            if (x > 126) { x = 0; y++; }
            for (i = 0; i < 6; i++)
                OLED_DrawPoint(x + i, y * 8, 1);
            OLED_SetPos(x, y);
            for (i = 0; i < 6; i++)
                WriteDat(asc2_0806[c][i]);
            x += 6;
            j++;
        }
        break;
    case 2:
        while (ch[j] != '\0') {
            c = ch[j] - 32;
            if (x > 120) { x = 0; y++; }
            OLED_SetPos(x, y);
            for (i = 0; i < 8; i++)
                WriteDat(asc2_1608[c][i]); 
            OLED_SetPos(x, y + 1);
            for (i = 0; i < 8; i++)
                WriteDat(asc2_1608[c][i + 8]);
            x += 8;
            j++;
        }
        break;
    }
}

void OLED_ShowCN(unsigned char x, unsigned char y, unsigned char N)
{
    unsigned char wm = 0;
    OLED_SetPos(x, y);
    for (wm = 0; wm < 16; wm++) {
        WriteDat(Hzk1[N][wm]);
    }
    OLED_SetPos(x, y + 1);
    for (wm = 0; wm < 16; wm++) {
        WriteDat(Hzk1[N][wm + 16]);
    }
}

void OLED_SetPos(unsigned char x, unsigned char y)
{
    WriteCmd(0xB0 + y);
    WriteCmd(((x & 0xF0) >> 4) | 0x10);
    WriteCmd((x & 0x0F) | 0x01);
}

void OLED_DrawBMP(unsigned char x0, unsigned char y0,
                  unsigned char x1, unsigned char y1, unsigned char BMP[])
{
    unsigned int j = 0;
    unsigned char x, y;
    if (y1 % 8 == 0) y = y1 / 8;
    else y = y1 / 8 + 1;
    for (y = y0; y < y1; y++) {
        OLED_SetPos(x0, y);
        for (x = x0; x < x1; x++) {
            WriteDat(BMP[j++]);
        }
    }
}

uint8_t OLED_Init(void)
{
#if OLED_DEBUG
    printf("\r\n[OLED] HW I2C mode, PB6=SCL PB7=SDA, addr=0x78\r\n");
#endif

    HAL_Delay(100);

    WriteCmd(0xAE);
    WriteCmd(0x20);
    WriteCmd(0x10);
    WriteCmd(0xB0);
    WriteCmd(0xC8);
    WriteCmd(0x00);
    WriteCmd(0x10);
    WriteCmd(0x40);
    WriteCmd(0x81);
    WriteCmd(0xFF);
    WriteCmd(0xA1);
    WriteCmd(0xA6);
    WriteCmd(0xA8);
    WriteCmd(0x3F);
    WriteCmd(0xA4);
    WriteCmd(0xD3);
    WriteCmd(0x00);
    WriteCmd(0xD5);
    WriteCmd(0xF0);
    WriteCmd(0xD9);
    WriteCmd(0x22);
    WriteCmd(0xDA);
    WriteCmd(0x12);
    WriteCmd(0xDB);
    WriteCmd(0x20);
    WriteCmd(0x8D);
    WriteCmd(0x14);
    WriteCmd(0xAF);

    OLED_Clear();
    OLED_Refresh();

#if OLED_DEBUG
    printf("[OLED] Init done.\r\n");
#endif
    return 0;
}

uint8_t OLED_I2C_Scan(void)
{
    printf("[OLED] I2C Scan: probing 0x78...\r\n");
    if (HAL_I2C_IsDeviceReady(&hi2c1, OLED_ADDRESS << 1, 2, 100) == HAL_OK) {
        printf("[OLED] FOUND device at 0x%02X\r\n", OLED_ADDRESS);
        return 0;
    }
    printf("[OLED] *** NO DEVICE FOUND at 0x%02X ***\r\n", OLED_ADDRESS);
    printf("[OLED] Check: VCC=3.3V, GND, SDA=PB7, SCL=PB6\r\n");
    return 1;
}

/*********************************************END OF FILE**********************/
