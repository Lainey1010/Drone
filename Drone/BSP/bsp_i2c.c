#include "bsp_i2c.h"

#define I2C_TIMEOUT  100000UL

static uint8_t I2C1_WaitEvent(uint32_t event)
{
    uint32_t timeout = I2C_TIMEOUT;

    while (!I2C_CheckEvent(I2C1, event))
    {
        if (--timeout == 0)
        {
            I2C_GenerateSTOP(I2C1, ENABLE);
            return 0;
        }
    }

    return 1;
}

static uint8_t I2C1_WaitFlagReset(uint32_t flag)
{
    uint32_t timeout = I2C_TIMEOUT;

    while (I2C_GetFlagStatus(I2C1, flag))
    {
        if (--timeout == 0)
        {
            I2C_GenerateSTOP(I2C1, ENABLE);
            return 0;
        }
    }

    return 1;
}

void I2C1_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    I2C_InitTypeDef  I2C_InitStructure;

    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);
    RCC_AHB1PeriphClockCmd(RCC_AHB1Periph_DMA1, ENABLE);

    GPIO_PinAFConfig(GPIOB, GPIO_PinSource8, GPIO_AF_I2C1);
    GPIO_PinAFConfig(GPIOB, GPIO_PinSource9, GPIO_AF_I2C1);

    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_8 | GPIO_Pin_9;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    I2C_DeInit(I2C1);

    I2C_SoftwareResetCmd(I2C1, ENABLE);
    I2C_SoftwareResetCmd(I2C1, DISABLE);

    I2C_InitStructure.I2C_ClockSpeed          = 400000;
    I2C_InitStructure.I2C_Mode                = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle           = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_OwnAddress1         = 0x00;
    I2C_InitStructure.I2C_Ack                 = I2C_Ack_Enable;
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_Init(I2C1, &I2C_InitStructure);

    I2C_Cmd(I2C1, ENABLE);
    I2C_AcknowledgeConfig(I2C1, ENABLE);
}

uint8_t I2C1_WriteByte(uint8_t dev_addr,
                       uint8_t reg_addr,
                       uint8_t data)
{
    if (!I2C1_WaitFlagReset(I2C_FLAG_BUSY))
        return 0;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT))
        return 0;

    I2C_Send7bitAddress(I2C1,
                        dev_addr << 1,
                        I2C_Direction_Transmitter);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
        return 0;

    I2C_SendData(I2C1, reg_addr);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED))
        return 0;

    I2C_SendData(I2C1, data);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED))
        return 0;

    I2C_GenerateSTOP(I2C1, ENABLE);

    return 1;
}

uint8_t I2C1_ReadBytes(uint8_t dev_addr,
                       uint8_t reg_addr,
                       uint8_t *buf,
                       uint16_t len)
{
    uint32_t timeout;

    if (buf == 0 || len == 0)
        return 0;

    if (!I2C1_WaitFlagReset(I2C_FLAG_BUSY))
        return 0;

    I2C_AcknowledgeConfig(I2C1, ENABLE);

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT))
        return 0;

    I2C_Send7bitAddress(I2C1,
                        dev_addr << 1,
                        I2C_Direction_Transmitter);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
        return 0;

    I2C_SendData(I2C1, reg_addr);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED))
        return 0;

    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT))
        return 0;

    I2C_Send7bitAddress(I2C1,
                        dev_addr << 1,
                        I2C_Direction_Receiver);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED))
        return 0;

    while (len)
    {
        if (len == 1)
        {
            I2C_AcknowledgeConfig(I2C1, DISABLE);
            I2C_GenerateSTOP(I2C1, ENABLE);
        }

        timeout = I2C_TIMEOUT;

        while (!I2C_CheckEvent(I2C1,
                               I2C_EVENT_MASTER_BYTE_RECEIVED))
        {
            if (--timeout == 0)
            {
                I2C_AcknowledgeConfig(I2C1, ENABLE);
                I2C_GenerateSTOP(I2C1, ENABLE);
                return 0;
            }
        }

        *buf++ = I2C_ReceiveData(I2C1);
        len--;
    }

    I2C_AcknowledgeConfig(I2C1, ENABLE);

    return 1;
}

uint8_t I2C1_ReadBytes_DMA(uint8_t dev_addr,
                           uint8_t reg_addr,
                           uint8_t *buf,
                           uint16_t len)
{
    DMA_InitTypeDef DMA_InitStructure;
    uint32_t timeout;

    if (buf == 0 || len == 0)
        return 0;

    if (!I2C1_WaitFlagReset(I2C_FLAG_BUSY))
        return 0;

    /* 先关闭 I2C DMA */
    I2C_DMACmd(I2C1, DISABLE);
    I2C_DMALastTransferCmd(I2C1, DISABLE);

    /* 关闭 DMA Stream */
    DMA_Cmd(DMA1_Stream0, DISABLE);

    timeout = I2C_TIMEOUT;
    while (DMA_GetCmdStatus(DMA1_Stream0) != DISABLE)
    {
        if (--timeout == 0)
            return 0;
    }

    DMA_DeInit(DMA1_Stream0);

    DMA_InitStructure.DMA_Channel            = DMA_Channel_1;
    DMA_InitStructure.DMA_PeripheralBaseAddr = (uint32_t)&I2C1->DR;
    DMA_InitStructure.DMA_Memory0BaseAddr    = (uint32_t)buf;
    DMA_InitStructure.DMA_DIR                = DMA_DIR_PeripheralToMemory;
    DMA_InitStructure.DMA_BufferSize         = len;
    DMA_InitStructure.DMA_PeripheralInc      = DMA_PeripheralInc_Disable;
    DMA_InitStructure.DMA_MemoryInc          = DMA_MemoryInc_Enable;
    DMA_InitStructure.DMA_PeripheralDataSize = DMA_PeripheralDataSize_Byte;
    DMA_InitStructure.DMA_MemoryDataSize     = DMA_MemoryDataSize_Byte;
    DMA_InitStructure.DMA_Mode               = DMA_Mode_Normal;
    DMA_InitStructure.DMA_Priority           = DMA_Priority_VeryHigh;
    DMA_InitStructure.DMA_FIFOMode           = DMA_FIFOMode_Disable;
    DMA_InitStructure.DMA_FIFOThreshold      = DMA_FIFOThreshold_Full;
    DMA_InitStructure.DMA_MemoryBurst        = DMA_MemoryBurst_Single;
    DMA_InitStructure.DMA_PeripheralBurst    = DMA_PeripheralBurst_Single;
    DMA_Init(DMA1_Stream0, &DMA_InitStructure);

    DMA_ClearFlag(DMA1_Stream0,
                  DMA_FLAG_TCIF0 |
                  DMA_FLAG_HTIF0 |
                  DMA_FLAG_TEIF0 |
                  DMA_FLAG_DMEIF0 |
                  DMA_FLAG_FEIF0);

    I2C_AcknowledgeConfig(I2C1, ENABLE);

    /* 1. START */
    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT))
        return 0;

    /* 2. 地址 + 写 */
    I2C_Send7bitAddress(I2C1,
                        dev_addr << 1,
                        I2C_Direction_Transmitter);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED))
        return 0;

    /* 3. 发送寄存器地址 */
    I2C_SendData(I2C1, reg_addr);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_BYTE_TRANSMITTED))
        return 0;

    /*
     * 关键：
     * DMA、I2C DMA 请求要在进入接收阶段前准备好
     */
    I2C_DMALastTransferCmd(I2C1, ENABLE);
    I2C_DMACmd(I2C1, ENABLE);
    DMA_Cmd(DMA1_Stream0, ENABLE);

    /* 4. Repeated START */
    I2C_GenerateSTART(I2C1, ENABLE);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_MODE_SELECT))
        return 0;

    /* 5. 地址 + 读 */
    I2C_Send7bitAddress(I2C1,
                        dev_addr << 1,
                        I2C_Direction_Receiver);
    if (!I2C1_WaitEvent(I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED))
        return 0;

    /* 6. 等待 DMA 完成 */
    timeout = I2C_TIMEOUT * 20;

    while (DMA_GetFlagStatus(DMA1_Stream0, DMA_FLAG_TCIF0) == RESET)
    {
        if (--timeout == 0)
        {
            DMA_Cmd(DMA1_Stream0, DISABLE);
            I2C_DMACmd(I2C1, DISABLE);
            I2C_DMALastTransferCmd(I2C1, DISABLE);
            I2C_GenerateSTOP(I2C1, ENABLE);
            return 0;
        }
    }

    /* 7. STOP */
    I2C_GenerateSTOP(I2C1, ENABLE);

    /* 8. 关闭 DMA */
    DMA_Cmd(DMA1_Stream0, DISABLE);
    I2C_DMACmd(I2C1, DISABLE);
    I2C_DMALastTransferCmd(I2C1, DISABLE);

    DMA_ClearFlag(DMA1_Stream0,
                  DMA_FLAG_TCIF0 |
                  DMA_FLAG_HTIF0 |
                  DMA_FLAG_TEIF0 |
                  DMA_FLAG_DMEIF0 |
                  DMA_FLAG_FEIF0);

    I2C_AcknowledgeConfig(I2C1, ENABLE);

    return 1;
}