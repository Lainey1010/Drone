#include "pmw3901.h"
#include "bsp_spi.h"

#define PMW3901_CS_LOW()      GPIO_ResetBits(GPIOB, GPIO_Pin_0)
#define PMW3901_CS_HIGH()     GPIO_SetBits(GPIOB, GPIO_Pin_0)

#define PMW3901_RST_LOW()     GPIO_ResetBits(GPIOB, GPIO_Pin_1)
#define PMW3901_RST_HIGH()    GPIO_SetBits(GPIOB, GPIO_Pin_1)

static void PMW3901_Delay(volatile uint32_t t)
{
    while (t--);
}

static void PMW3901_DelayMs(uint32_t ms)
{
    while (ms--)
    {
        PMW3901_Delay(84000);
    }
}

void PMW3901_GPIO_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);

    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_1;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_OUT;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    PMW3901_CS_HIGH();
    PMW3901_RST_HIGH();
}

uint8_t PMW3901_ReadReg(uint8_t reg)
{
    uint8_t data;

    PMW3901_CS_LOW();
    PMW3901_Delay(100);

    SPI1_ReadWriteByte(reg & 0x7F);

    PMW3901_Delay(100);

    data = SPI1_ReadWriteByte(0x00);

    PMW3901_CS_HIGH();

    PMW3901_Delay(100);

    return data;
}

void PMW3901_WriteReg(uint8_t reg, uint8_t data)
{
    PMW3901_CS_LOW();
    PMW3901_Delay(100);

    SPI1_ReadWriteByte(reg | 0x80);
    SPI1_ReadWriteByte(data);

    PMW3901_CS_HIGH();

    PMW3901_Delay(100);
}

uint8_t PMW3901_ReadID(void)
{
    return PMW3901_ReadReg(PMW3901_PRODUCT_ID);
}

uint8_t PMW3901_Init(void)
{
    uint8_t id;

    PMW3901_GPIO_Init();
    SPI1_Init();

    PMW3901_CS_HIGH();

    PMW3901_RST_LOW();
    PMW3901_DelayMs(10);
    PMW3901_RST_HIGH();
    PMW3901_DelayMs(50);

    id = PMW3901_ReadID();

    if (id != 0x49)
    {
        return 0;
    }

    /* Power-up reset */
    PMW3901_WriteReg(0x3A, 0x5A);
    PMW3901_DelayMs(5);

    /* 清除一次运动寄存器 */
    PMW3901_ReadReg(0x02);
    PMW3901_ReadReg(0x03);
    PMW3901_ReadReg(0x04);
    PMW3901_ReadReg(0x05);
    PMW3901_ReadReg(0x06);

    /* PMW3901 初始化寄存器序列 */
    PMW3901_WriteReg(0x7F, 0x00);
    PMW3901_WriteReg(0x55, 0x01);
    PMW3901_WriteReg(0x50, 0x07);

    PMW3901_WriteReg(0x7F, 0x0E);
    PMW3901_WriteReg(0x43, 0x10);

    PMW3901_WriteReg(0x7F, 0x00);
    PMW3901_WriteReg(0x51, 0x7B);
    PMW3901_WriteReg(0x50, 0x00);
    PMW3901_WriteReg(0x55, 0x00);

    PMW3901_WriteReg(0x7F, 0x0E);
    PMW3901_ReadReg(0x67);
    PMW3901_WriteReg(0x48, 0x0C);
    PMW3901_WriteReg(0x6F, 0x06);
    PMW3901_WriteReg(0x7F, 0x00);
    PMW3901_WriteReg(0x5B, 0xA0);
    PMW3901_WriteReg(0x4E, 0xA8);
    PMW3901_WriteReg(0x5A, 0x50);
    PMW3901_WriteReg(0x40, 0x80);

    PMW3901_WriteReg(0x7F, 0x00);
    PMW3901_WriteReg(0x5A, 0x10);
    PMW3901_WriteReg(0x54, 0x00);

    PMW3901_WriteReg(0x7F, 0x0E);
    PMW3901_WriteReg(0x41, 0xB3);
    PMW3901_WriteReg(0x43, 0xF1);
    PMW3901_WriteReg(0x45, 0x14);
    PMW3901_WriteReg(0x5F, 0x34);
    PMW3901_WriteReg(0x7B, 0x08);
    PMW3901_WriteReg(0x7F, 0x00);
    PMW3901_WriteReg(0x5B, 0x80);
    PMW3901_WriteReg(0x5C, 0x80);
    PMW3901_WriteReg(0x5D, 0x80);
    PMW3901_WriteReg(0x5E, 0x80);

    PMW3901_WriteReg(0x7F, 0x14);
    PMW3901_WriteReg(0x6A, 0x18);
    PMW3901_WriteReg(0x6B, 0x18);
    PMW3901_WriteReg(0x6C, 0x18);
    PMW3901_WriteReg(0x6D, 0x18);

    PMW3901_WriteReg(0x7F, 0x00);
    PMW3901_WriteReg(0x7F, 0x00);

    PMW3901_DelayMs(10);

    return 1;
}

uint8_t PMW3901_ReadMotion(pmw3901_t *flow)
{
    uint8_t buf[12];
    uint8_t i;

    if (flow == 0)
        return 0;

    PMW3901_CS_LOW();
    PMW3901_Delay(100);

    SPI1_ReadWriteByte(PMW3901_MOTION_BURST & 0x7F);

    PMW3901_Delay(500);

    for (i = 0; i < 12; i++)
    {
        buf[i] = SPI1_ReadWriteByte(0x00);
    }

    PMW3901_CS_HIGH();
    PMW3901_Delay(100);

    flow->motion = buf[0];

    flow->dx = (int16_t)((buf[3] << 8) | buf[2]);
    flow->dy = (int16_t)((buf[5] << 8) | buf[4]);

    flow->quality = buf[6];

    return 1;
}