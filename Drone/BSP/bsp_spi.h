#ifndef __BSP_SPI_H
#define __BSP_SPI_H

#include "stm32f4xx.h"
#include <stdint.h>

void SPI1_Init(void);
uint8_t SPI1_ReadWriteByte(uint8_t data);

#endif