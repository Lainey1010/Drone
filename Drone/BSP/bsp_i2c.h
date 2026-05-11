#ifndef __BSP_I2C_H
#define __BSP_I2C_H

#include "stm32f4xx.h"
#include <stdint.h>

void I2C1_Init(void);

uint8_t I2C1_WriteByte(uint8_t dev_addr,
                       uint8_t reg_addr,
                       uint8_t data);

uint8_t I2C1_ReadBytes(uint8_t dev_addr,
                       uint8_t reg_addr,
                       uint8_t *buf,
                       uint16_t len);

/* I2C1 DMA 读取，适合 MPU9250 连续读 14 字节 */
uint8_t I2C1_ReadBytes_DMA(uint8_t dev_addr,
                           uint8_t reg_addr,
                           uint8_t *buf,
                           uint16_t len);

#endif