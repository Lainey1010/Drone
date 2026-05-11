#include "mpu9250.h"
#include "bsp_i2c.h"

/* 寄存器定义 */
#define MPU_PWR_MGMT_1     0x6B
#define MPU_SMPLRT_DIV     0x19
#define MPU_CONFIG         0x1A
#define MPU_GYRO_CONFIG    0x1B
#define MPU_ACCEL_CONFIG   0x1C
#define MPU_ACCEL_CONFIG2  0x1D
#define MPU_INT_PIN_CFG    0x37
#define MPU_ACCEL_XOUT_H   0x3B

uint8_t MPU9250_Init(void)
{
    uint8_t id = 0;

    if (!I2C1_ReadBytes(MPU9250_ADDR, MPU9250_WHO_AM_I, &id, 1))
    {
        return 0;
    }

    if (id != 0x70 && id != 0x71 && id != 0x73)
    {
        return 0;
    }

    /* 唤醒并配置寄存器 */
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_PWR_MGMT_1, 0x00)) return 0;
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_SMPLRT_DIV, 0x07)) return 0;
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_CONFIG, 0x03)) return 0;
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_GYRO_CONFIG, 0x18)) return 0;
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_ACCEL_CONFIG, 0x10)) return 0;
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_ACCEL_CONFIG2, 0x03)) return 0;
    if (!I2C1_WriteByte(MPU9250_ADDR, MPU_INT_PIN_CFG, 0x02)) return 0;

    return 1;
}

uint8_t MPU9250_ReadRaw(mpu9250_t *imu)
{
    uint8_t buf[14];

    if (imu == 0)
    {
        return 0;
    }

    /* 使用 I2C DMA 连续读取 14 字节 */
    if (!I2C1_ReadBytes_DMA(MPU9250_ADDR,
                            MPU_ACCEL_XOUT_H,
                            buf,
                            14))
    {
        return 0;
    }

    imu->ax_raw = (int16_t)((buf[0] << 8) | buf[1]);
    imu->ay_raw = (int16_t)((buf[2] << 8) | buf[3]);
    imu->az_raw = (int16_t)((buf[4] << 8) | buf[5]);

    imu->gx_raw = (int16_t)((buf[8] << 8) | buf[9]);
    imu->gy_raw = (int16_t)((buf[10] << 8) | buf[11]);
    imu->gz_raw = (int16_t)((buf[12] << 8) | buf[13]);

    /* ±8g：4096 LSB/g */
    imu->ax_g = imu->ax_raw / 4096.0f;
    imu->ay_g = imu->ay_raw / 4096.0f;
    imu->az_g = imu->az_raw / 4096.0f;

    /* ±2000dps：16.4 LSB/(°/s) */
    imu->gx_dps = imu->gx_raw / 16.4f;
    imu->gy_dps = imu->gy_raw / 16.4f;
    imu->gz_dps = imu->gz_raw / 16.4f;

    imu->data_ready = 1;

    return 1;
}

uint8_t MPU9250_Update(mpu9250_t *imu)
{
    static uint32_t last_tick = 0;
    extern uint32_t GetTick(void);

    if ((GetTick() - last_tick) < 5)
    {
        return 0;
    }

    last_tick = GetTick();

    return MPU9250_ReadRaw(imu);
}