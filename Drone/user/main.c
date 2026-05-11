#include "stm32f4xx.h"
#include "bsp_i2c.h"
#include "usart.h"
#include <stdio.h>

#define MPU9250_ADDR      0x68
#define MPU9250_WHO_AM_I  0x75

int main(void)
{
    uint8_t id = 0;

    USART1_Init();
    I2C1_Init();

    while (1)
    {
        if (I2C1_ReadBytes(MPU9250_ADDR,
                           MPU9250_WHO_AM_I,
                           &id,
                           1))
        {
            printf("WHO_AM_I = 0x%02X\r\n", id);
        }
        else
        {
            printf("I2C Read Failed\r\n");
        }

        Delay_ms(1000);
    }
}