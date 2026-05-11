#ifndef __MPU9250_H
#define __MPU9250_H
#include <stdint.h>
#define MPU9250_ADDR  0x68      // GY-91 上 SDO 接 GND
#define AK8963_ADDR   0x0C      // 内部磁力计
#define MPU9250_WHO_AM_I 0x75   // 身份寄存器

typedef struct {
    int16_t ax_raw, ay_raw, az_raw;
    int16_t gx_raw, gy_raw, gz_raw;
    float ax_g, ay_g, az_g;
    float gx_dps, gy_dps, gz_dps;
    uint8_t data_ready;
} mpu9250_t;

uint8_t MPU9250_Init(void);
uint8_t MPU9250_ReadRaw(mpu9250_t *imu);
uint8_t MPU9250_Update(mpu9250_t *imu);

#endif