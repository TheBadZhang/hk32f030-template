/**
  ******************************************************************************
  * @file    hk32f030m_it.c
  * @author  HK32F030M_SDK
  * @brief   I2C1 从机中断服务程序
  *          移植自原厂 20_I2Cslave 工程 src/hk32f030m_it.c
  * @note    从机“寄存器”模型（与原厂一致）：
  *          - 主机写事务：第 1 个字节为寄存器地址，后续字节为数据；
  *          - I2C_REG_TEST_ADD(0x00) 为 10 字节测试寄存器：
  *              主机读 → 依次发送 I2C_REG_SEND_TEST[0..9]（初值 0x20~0x29，循环）；
  *              主机写 → 依次保存到 I2C_REG_RECEIVE_TEST[0..9]（循环）；
  *          - 主机读非 0x00 的寄存器地址 → 返回 0xFA（无此寄存器）；
  *          - 读偏移越界返回 0xFB 的分支因偏移到 10 即回绕而实际不可达，原样保留；
  *          - STOPF 中断中更新 send_data_lens / receive_data_lens，主循环据此打印。
  *          原厂本文件中的 NMI/HardFault/SVC/PendSV/SysTick 空函数已移除：
  *          startup_hk32f030m.s 为这些向量提供弱定义兜底，且 SysTick_Handler
  *          必须由 bsp_delay.c 的 weak 版本提供（否则 delay_ms 失效），
  *          因此 example 的 it.c 不得再定义 SysTick_Handler。
  ******************************************************************************
  */

#include "main.h"
#include "hk32f030m_it.h"

/* ============================ I2C 从机状态定义 ============================ */
#define I2C_DEVICE                     I2C1

/* 读未知/越界寄存器时返回的数据 */
#define I2C_DEVICE_DR_NULL_R           0xFA
#define I2C_DEVICE_DR_NULL_S           0xFB

/* ISR[7:1] 事件标志：TCR, TC, STOPF, NACKF, ADDR, RXNE, TXIS */
#define I2C_STATUS_EVT_MASK            ((uint32_t)0x000000FE)
/* ISR[10:8] 错误标志：OVR, ARLO, BERR */
#define I2C_STATUS_ERR_MASK            ((uint32_t)0x00000700)

/* 测试寄存器：10 字节，标识地址 0x00 */
#define I2C_REG_TEST_SIZE              10
#define I2C_REG_TEST_ADD               ((uint8_t)0x00)

/* 设备方向 / 状态标志 */
#define I2C_DEVICE_FLAG_DIR_SEND       ((uint32_t)0x80000000)
#define I2C_DEVICE_FLAG_READ           ((uint32_t)0x40000000)
#define I2C_DEVICE_FLAG_NACK           ((uint32_t)0x20000000)
#define I2C_DEVICE_FLAG_WRITE          ((uint32_t)0x10000000)
#define I2C_DEVICE_FLAG_ERROR          ((uint32_t)0x08000000)

/* 原厂用 Keil 的 __packed 修饰；本结构体仅 3 个 uint32_t，GCC 下无填充差异，省略 */
typedef struct
{
  uint32_t I2C_DeviceFlag;   /* 方向 / NACK / ERROR 标志 */
  uint32_t I2C_EventStatus;  /* ISR 事件标志快照 */
  uint32_t I2C_ErrorStatus;  /* ISR 错误标志快照 */
} I2C_DEVICE_TypeDef;

/* ============================ 从机运行变量 ================================ */
I2C_DEVICE_TypeDef i2c_dev;

uint8_t I2CFirstByteFlag     = 0;  /* 是否已收到“寄存器地址”首字节 */
uint8_t I2CAddressOffset     = 0;  /* 主机写入的寄存器地址 */
uint8_t i2c_regtemp          = 0;
uint8_t I2C_DEVICE_REGADDRESS = 0; /* 当前访问的寄存器地址 */
uint8_t I2C_DEVICE_REGOFFSET  = 0; /* 当前访问的寄存器偏移 */

/* 测试寄存器内容：主机读时发送（初值 0x20~0x29），主机写时保存 */
uint8_t I2C_REG_SEND_TEST[I2C_REG_TEST_SIZE] =
    {0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29};
uint8_t I2C_REG_RECEIVE_TEST[I2C_REG_TEST_SIZE] = {0};
uint8_t receive_data_lens = 0;
uint8_t send_data_lens    = 0;

/**
  * @brief  I2C1 中断服务函数（从机收发状态机）
  * @param  无
  * @retval 无
  */
void I2C1_IRQHandler(void)
{
  uint32_t temp = 0;

  /* 读取本次触发的事件/错误标志快照 */
  temp = I2C_DEVICE->ISR;
  i2c_dev.I2C_EventStatus = (uint32_t)(temp & I2C_STATUS_EVT_MASK);
  i2c_dev.I2C_ErrorStatus = (uint32_t)(temp & I2C_STATUS_ERR_MASK);

  /* ==================================================== */
  /*      从机地址匹配（ADDR）：判断本次事务方向            */
  /* ==================================================== */
  if ((i2c_dev.I2C_EventStatus & I2C_ISR_ADDR) != 0)
  {
    I2C_ClearFlag(I2C1, I2C_FLAG_ADDR);

    if ((I2C_DEVICE->ISR & I2C_ISR_DIR) != 0)
    {
      /* DIR=1：主机读，从机发送（后续进入 TXIS 流程） */
      i2c_dev.I2C_DeviceFlag |= I2C_DEVICE_FLAG_DIR_SEND;
    }
    else
    {
      /* DIR=0：主机写，从机接收（后续进入 RXNE 流程） */
      i2c_dev.I2C_DeviceFlag &= ~I2C_DEVICE_FLAG_DIR_SEND;
      I2CFirstByteFlag = 0;
    }
  }

  /* ==================================================== */
  /*      从机发送（TXIS）：主机读数据，从机写 TXDR          */
  /* ==================================================== */
  if ((i2c_dev.I2C_EventStatus & I2C_ISR_TXIS) != 0)
  {
    if (I2C_DEVICE_REGADDRESS == I2C_REG_TEST_ADD)  /* 读写测试寄存器 */
    {
      if (I2C_DEVICE_REGOFFSET < I2C_REG_TEST_SIZE)
      {
        I2C_DEVICE->TXDR = I2C_REG_SEND_TEST[I2C_DEVICE_REGOFFSET];
        I2C_DEVICE_REGOFFSET++;
        if (I2C_DEVICE_REGOFFSET >= I2C_REG_TEST_SIZE)
        {
          I2C_DEVICE_REGOFFSET = 0;
        }
      }
      else
      {
        I2C_DEVICE->TXDR = I2C_DEVICE_DR_NULL_S;
      }
    }
    else
    {
      I2C_DEVICE->TXDR = I2C_DEVICE_DR_NULL_R;
    }
  }

  /* ==================================================== */
  /*      从机接收（RXNE）：主机写数据，从机读 RXDR           */
  /* ==================================================== */
  if ((i2c_dev.I2C_EventStatus & I2C_ISR_RXNE) != 0)
  {
    if (I2CFirstByteFlag != 0)
    {
      /* 数据字节：按寄存器偏移保存到测试寄存器 */
      if (I2C_DEVICE_REGADDRESS == I2C_REG_TEST_ADD)  /* 读写测试寄存器 */
      {
        if (I2C_DEVICE_REGOFFSET < I2C_REG_TEST_SIZE)
        {
          I2C_REG_RECEIVE_TEST[I2C_DEVICE_REGOFFSET] = I2C_DEVICE->RXDR;
          I2C_DEVICE_REGOFFSET++;
          if (I2C_DEVICE_REGOFFSET >= I2C_REG_TEST_SIZE)
          {
            I2C_DEVICE_REGOFFSET = 0;
          }
        }
        else
        {
          i2c_regtemp = I2C_DEVICE->RXDR;  /* 越界数据丢弃 */
        }
      }
      else
      {
        i2c_regtemp = I2C_DEVICE->RXDR;
        i2c_regtemp = 0;
      }
    }
    else
    {
      /* 首字节：寄存器地址 */
      I2CAddressOffset      = I2C_DEVICE->RXDR;
      I2C_DEVICE_REGADDRESS = I2CAddressOffset;
      I2C_DEVICE_REGOFFSET  = 0;
      I2CFirstByteFlag++;
    }
  }

  /* ==================================================== */
  /*      应答失败（NACKF）                                   */
  /* ==================================================== */
  if ((i2c_dev.I2C_EventStatus & I2C_ISR_NACKF) != 0)
  {
    I2C_ClearFlag(I2C1, I2C_FLAG_NACKF);
    if (I2CFirstByteFlag != 0)
    {
      I2CFirstByteFlag = 0;
    }
    i2c_dev.I2C_DeviceFlag |= I2C_DEVICE_FLAG_NACK;
  }

  /* ==================================================== */
  /*      停止信号（STOPF）：一次事务结束，更新打印计数       */
  /* ==================================================== */
  if ((i2c_dev.I2C_EventStatus & I2C_ISR_STOPF) != 0)
  {
    if (I2CFirstByteFlag != 0)
    {
      I2CFirstByteFlag = 0;
    }

    if ((i2c_dev.I2C_DeviceFlag & I2C_DEVICE_FLAG_DIR_SEND) == 0)
    {
      /* 写事务：记录从机收到的字节数 */
      if (receive_data_lens == 0)
      {
        receive_data_lens = I2C_DEVICE_REGOFFSET;
      }
    }
    else
    {
      /* 读事务：记录从机发送的字节数 */
      if (send_data_lens == 0)
      {
        send_data_lens = I2C_DEVICE_REGOFFSET;
      }
    }

    I2C_ClearFlag(I2C1, I2C_FLAG_STOPF);
  }

  /* ==================================================== */
  /*      总线错误（BERR / ARLO / OVR）                       */
  /* ==================================================== */
  if ((i2c_dev.I2C_ErrorStatus & I2C_ISR_BERR) != 0)  /* 总线错误 */
  {
    I2C_DEVICE->ICR = I2C_ICR_BERRCF;
    i2c_dev.I2C_DeviceFlag |= I2C_DEVICE_FLAG_ERROR;
  }

  if ((i2c_dev.I2C_ErrorStatus & I2C_ISR_ARLO) != 0)  /* 仲裁丢失 */
  {
    I2C_DEVICE->ICR = I2C_ICR_ARLOCF;
    i2c_dev.I2C_DeviceFlag |= I2C_DEVICE_FLAG_ERROR;
  }

  if ((i2c_dev.I2C_ErrorStatus & I2C_ISR_OVR) != 0)   /* 上溢/下溢 */
  {
    I2C_DEVICE->ICR = I2C_ICR_OVRCF;
    i2c_dev.I2C_DeviceFlag |= I2C_DEVICE_FLAG_ERROR;
  }
}
