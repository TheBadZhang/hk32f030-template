/**
  ******************************************************************************
  * @file    iic.c
  * @author  HK32F030M_SDK
  * @brief   I2C1 从机初始化（移植自原厂 20_I2Cslave 工程 src/iic.c）
  * @note    - I2C1 从机初始化：7 位地址 0x58（OAR1 写 0xB0），
  *            PC5 = SDA / PC6 = SCL（AF0，开漏 + 上拉）
  *          - HKIIC_Read / HKIIC_Write 是原厂 iic.c 中保留的主机模式辅助函数，
  *            本从机例程未调用（链接时 --gc-sections 会丢弃未引用代码），
  *            保留仅为与原厂工程对照，请勿在从机模式下调用
  *          - 从机收发状态机与中断处理见 hk32f030m_it.c 的 I2C1_IRQHandler
  ******************************************************************************
  */

#include "main.h"
#include "iic.h"

/**
  * @brief  I2C1 从机初始化
  * @note   I2C_Timing = 0x00210507（SYSCLK 32MHz 下约 400kHz）；
  *         从机地址见 iic.h 的 I2C_SLAVE_ADDR
  * @param  无
  * @retval 无
  */
void HKIIC_Init(void)
{
  I2C_InitTypeDef  I2C_InitStructure;
  GPIO_InitTypeDef GPIO_InitStructure;
  NVIC_InitTypeDef NVIC_InitStructure;

  /* I2C 引脚（GPIOC）与 I2C1 外设时钟使能 */
  RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOC, ENABLE);
  RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1, ENABLE);

  /* PC5 = I2C1_SDA，PC6 = I2C1_SCL：复用开漏输出 + 上拉 */
  GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_5 | GPIO_Pin_6;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_Level_2;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
  GPIO_Init(GPIOC, &GPIO_InitStructure);

  GPIO_PinAFConfig(GPIOC, GPIO_PinSource5, GPIO_AF_0);  /* SDA */
  GPIO_PinAFConfig(GPIOC, GPIO_PinSource6, GPIO_AF_0);  /* SCL */

  /* I2C1 中断（从机事件）优先级配置 */
  NVIC_InitStructure.NVIC_IRQChannel         = I2C1_IRQn;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 1;
  NVIC_InitStructure.NVIC_IRQChannelCmd      = ENABLE;
  NVIC_Init(&NVIC_InitStructure);

  /* 使能从机相关中断：TXIS / ERRI / TCI / STOPI / NACKI / ADDRI / RXI */
  I2C_ITConfig(I2C1, I2C_IT_TXI | I2C_IT_ERRI | I2C_IT_TCI | I2C_IT_STOPI |
                         I2C_IT_NACKI | I2C_IT_ADDRI | I2C_IT_RXI, ENABLE);

  /* I2C1 初始化（从机） */
  I2C_InitStructure.I2C_Timing              = 0x00210507;
  I2C_InitStructure.I2C_AnalogFilter        = I2C_AnalogFilter_Enable;
  I2C_InitStructure.I2C_DigitalFilter       = 0;
  I2C_InitStructure.I2C_Mode                = I2C_Mode_I2C;
  I2C_InitStructure.I2C_OwnAddress1         = I2C_SLAVE_ADDR; /* 0xB0 → 7 位 0x58 */
  I2C_InitStructure.I2C_Ack                 = I2C_Ack_Enable;
  I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;

  I2C_Init(I2C1, &I2C_InitStructure);

  /* 使能 I2C1 */
  I2C_Cmd(I2C1, ENABLE);
}

/**
  * @brief  I2C 主机模式读数据（原厂保留函数，本例程未调用）
  * @param  SalveAddr：从机 8 位写地址（如 EEPROM 的 0xA0）
  * @param  startaddr：从机内部寄存器/存储地址
  * @param  buffer：接收缓冲区
  * @param  Length：读取字节数
  * @retval 无
  */
void HKIIC_Read(uint8_t SalveAddr, uint8_t startaddr, uint8_t *buffer, uint8_t Length)
{
  uint8_t i;

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY));  /* 等待总线空闲 */

  /* 先发寄存器地址（软件结束模式） */
  I2C_TransferHandling(I2C1, SalveAddr, 1, I2C_SoftEnd_Mode, I2C_Generate_Start_Write);

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_TXIS) == RESET);  /* 等待发送寄存器空 */

  I2C_SendData(I2C1, startaddr);

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_TC) == RESET);    /* 等待发送完成 */

  /* 重新产生 START，读取 Length 字节（自动结束模式） */
  I2C_TransferHandling(I2C1, SalveAddr, Length, I2C_AutoEnd_Mode, I2C_Generate_Start_Read);

  for (i = 0; i < Length; i++)
  {
    while (I2C_GetFlagStatus(I2C1, I2C_FLAG_RXNE) == RESET);  /* 等待接收数据 */

    buffer[i] = I2C_ReceiveData(I2C1);
  }

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_STOPF) == RESET);   /* 等待 STOP */
  I2C_ClearFlag(I2C1, I2C_FLAG_STOPF);
}

/**
  * @brief  I2C 主机模式写数据（原厂保留函数，本例程未调用）
  * @param  SalveAddr：从机 8 位写地址（如 EEPROM 的 0xA0）
  * @param  startaddr：从机内部寄存器/存储地址
  * @param  buffer：待发送数据缓冲区
  * @param  Length：发送字节数
  * @retval 无
  */
void HKIIC_Write(uint8_t SalveAddr, uint8_t startaddr, uint8_t *buffer, uint8_t Length)
{
  uint8_t i;

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_BUSY));  /* 等待总线空闲 */

  /* 先发寄存器地址（Reload 模式，之后继续发送数据） */
  I2C_TransferHandling(I2C1, SalveAddr, 1, I2C_Reload_Mode, I2C_Generate_Start_Write);

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_TXIS) == RESET);  /* 等待发送寄存器空 */

  I2C_SendData(I2C1, startaddr);

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_TCR) == RESET);  /* 等待 Reload 结束 */

  /* 重新装载 NBYTES，继续发送数据（自动结束模式，不再产生 START） */
  I2C_TransferHandling(I2C1, SalveAddr, Length, I2C_AutoEnd_Mode, I2C_No_StartStop);

  for (i = 0; i < Length; i++)
  {
    while (I2C_GetFlagStatus(I2C1, I2C_FLAG_TXIS) == RESET);  /* 等待发送寄存器空 */

    I2C_SendData(I2C1, buffer[i]);
  }

  while (I2C_GetFlagStatus(I2C1, I2C_FLAG_STOPF) == RESET);   /* 等待 STOP */
  I2C_ClearFlag(I2C1, I2C_FLAG_STOPF);
}
