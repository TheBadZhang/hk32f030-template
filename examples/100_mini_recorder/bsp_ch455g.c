/**
  ******************************************************************************
  * @file    bsp_ch455g.c
  * @author  HK32F030M_SDK
  * @brief   CH455G 数码管驱动及键盘控制芯片 板级支持包源码
  * @note    根据 CH455 中文手册（版本 1E，ch455g.PDF）编写
  *          2 线串行接口时序（兼容 I2C，高位在前）：
  *            启动：SCL 高电平期间 SDA 下降沿
  *            停止：SCL 高电平期间 SDA 上升沿
  *            写操作：启动、字节1、应答1、字节2、应答2、停止（应答固定为 1）
  *            读操作：启动、字节1、应答1、输入字节2、应答2、停止
  ******************************************************************************
  */

#include "bsp_ch455g.h"
#include "bsp_delay.h"

#include <stdio.h>

/* 软件显示缓冲区：s_led[0]~s_led[3] 对应 DIG0~DIG3，
   位 0~6 对应 SEG0~SEG6（7 段模式下 SEG7 用于中断，不使用） */
static uint8_t s_led[4] = {0, 0, 0, 0};

/* 按键事件：中断中写入，主循环读取后清零 */
static volatile uint8_t s_key_event = 0;

/* 伪随机数种子 */
static uint32_t s_rng_seed = 0x5A5A1234;

/* ==================== 物理 LED 映射表 ====================
 * 硬件布局：2 行 × 14 列 = 28 颗 LED（列 0~13，行 1~2）
 * 实测接线映射（逻辑 dig/seg → 物理 列,行）：
 *   DIG0: seg0~6 → 列7~10（seg6 在 列10,行1）
 *   DIG1: seg6~0 → 列0~3（seg0 在 列3,行1）
 *   DIG2: seg0~6 → 列13~10（seg0 在 列13,行2）
 *   DIG3: seg0~6 → 列3~6（seg0 在 列3,行2）
 * 物理序号 idx = 列×2 + (行-1)，即按列从左到右、每列上行→下行排列
 * 以下两个表：idx → (dig, seg)
 */
static const uint8_t s_led_dig_map[28] = {
  1,1,1,1,1,1,1, 3,3,3,3,3,3,3,   /* idx 0~13：列 0~6 */
  0,0,0,0,0,0,0, 2,2,2,2,2,2,2    /* idx 14~27：列 7~13 */
};
static const uint8_t s_led_seg_map[28] = {
  6,5,4,3,2,1,0, 0,1,2,3,4,5,6,   /* idx 0~13 */
  0,1,2,3,4,5,6, 6,5,4,3,2,1,0    /* idx 14~27 */
};

/* ============================ 底层宏定义 ================================= */
#define CH455G_SCL_H  GPIO_SetBits(CH455G_SCL_GPIO_PORT, CH455G_SCL_GPIO_PIN)
#define CH455G_SCL_L  GPIO_ResetBits(CH455G_SCL_GPIO_PORT, CH455G_SCL_GPIO_PIN)
#define CH455G_SDA_H  GPIO_SetBits(CH455G_SDA_GPIO_PORT, CH455G_SDA_GPIO_PIN)
#define CH455G_SDA_L  GPIO_ResetBits(CH455G_SDA_GPIO_PORT, CH455G_SDA_GPIO_PIN)
#define CH455G_SDA_READ() GPIO_ReadInputDataBit(CH455G_SDA_GPIO_PORT, CH455G_SDA_GPIO_PIN)

/* SDA 方向切换（直接操作 MODER，参考 bsp_i2c_gpio.c） */
#define CH455G_SDA_OUT() do { \
  CH455G_SDA_GPIO_PORT->MODER &= ~(0x3UL << (CH455G_SDA_GPIO_SOURCE * 2)); \
  CH455G_SDA_GPIO_PORT->MODER |=  (0x1UL << (CH455G_SDA_GPIO_SOURCE * 2)); \
} while (0)
#define CH455G_SDA_IN() do { \
  CH455G_SDA_GPIO_PORT->MODER &= ~(0x3UL << (CH455G_SDA_GPIO_SOURCE * 2)); \
} while (0)

/* ============================ 内部函数 =================================== */
/**
  * @brief  简单延时（数据手册时序最小 100ns，@32MHz 该循环足够）
  * @param  无
  * @retval 无
  */
static void CH455G_Delay(void)
{
  volatile uint32_t i;
  for (i = 0; i < 40; i++) {}
}

/**
  * @brief  2 线串行启动信号：SCL 高电平期间 SDA 下降沿
  * @param  无
  * @retval 无
  */
static void CH455G_Start(void)
{
  CH455G_SDA_OUT();
  CH455G_SDA_H;
  CH455G_SCL_H;
  CH455G_Delay();
  CH455G_SDA_L;
  CH455G_Delay();
  CH455G_SCL_L;
}

/**
  * @brief  2 线串行停止信号：SCL 高电平期间 SDA 上升沿
  * @param  无
  * @retval 无
  */
static void CH455G_Stop(void)
{
  CH455G_SDA_OUT();
  CH455G_SCL_L;
  CH455G_SDA_L;
  CH455G_Delay();
  CH455G_SCL_H;
  CH455G_Delay();
  CH455G_SDA_H;
  CH455G_Delay();
}

/**
  * @brief  发送一个字节（高位在前），随后输出应答时钟（应答固定为 1）
  * @param  byte：待发送字节
  * @retval 无
  */
static void CH455G_WriteByte(uint8_t byte)
{
  uint8_t i;
  for (i = 0; i < 8; i++)
  {
    if (byte & 0x80)
    {
      CH455G_SDA_H;
    }
    else
    {
      CH455G_SDA_L;
    }
    byte <<= 1;
    CH455G_Delay();
    CH455G_SCL_H;
    CH455G_Delay();
    CH455G_SCL_L;
    CH455G_Delay();
  }
  /* 应答时钟：释放 SDA，应答固定为 1（CH455 无真正应答位） */
  CH455G_SDA_H;
  CH455G_Delay();
  CH455G_SCL_H;
  CH455G_Delay();
  CH455G_SCL_L;
  CH455G_Delay();
}

/**
  * @brief  接收一个字节（高位在前），随后输出应答时钟
  * @param  无
  * @retval 读到的字节
  */
static uint8_t CH455G_ReadByte(void)
{
  uint8_t i;
  uint8_t byte = 0;

  CH455G_SDA_IN();   /* 释放 SDA，由 CH455 驱动 */
  for (i = 0; i < 8; i++)
  {
    CH455G_SCL_H;
    CH455G_Delay();
    byte <<= 1;
    if (CH455G_SDA_READ() != 0)
    {
      byte |= 0x01;
    }
    CH455G_SCL_L;
    CH455G_Delay();
  }
  /* 应答时钟：主机输出应答（固定为 1） */
  CH455G_SDA_OUT();
  CH455G_SDA_H;
  CH455G_SCL_H;
  CH455G_Delay();
  CH455G_SCL_L;
  CH455G_Delay();
  return byte;
}

/**
  * @brief  写操作：启动、字节1、字节2、停止（2 个字节命令）
  * @param  cmd1：字节 1（命令）
  * @param  cmd2：字节 2（数据）
  * @retval 无
  */
static void CH455G_WriteCmd(uint8_t cmd1, uint8_t cmd2)
{
  CH455G_Start();
  CH455G_WriteByte(cmd1);
  CH455G_WriteByte(cmd2);
  CH455G_Stop();
}

/**
  * @brief  伪随机数（线性同余）
  * @param  无
  * @retval 随机数（16 位）
  */
static uint32_t CH455G_Rng(void)
{
  s_rng_seed = s_rng_seed * 1103515245UL + 12345UL;
  return (s_rng_seed >> 16) & 0x7FFF;
}

/* ============================ 对外接口 =================================== */
/**
  * @brief  总线释放序列：SCL 翻转 9 个脉冲，让 CH455 复位接收状态机
  * @note   上电后 CH455 可能处于未知/中间状态，先给 9 个时钟脉冲
  *         再发启动信号，确保后续命令被正确识别（标准 I2C 总线恢复法）
  * @param  无
  * @retval 无
  */
static void CH455G_BusRelease(void)
{
  uint8_t i;

  /* SDA 释放（由 CH455 驱动，上拉为高） */
  CH455G_SDA_IN();
  /* SCL 空闲高 */
  CH455G_SCL_H;
  CH455G_Delay();

  /* 9 个 SCL 脉冲：若 CH455 正在输出数据会释放 SDA，回到空闲态 */
  for (i = 0; i < 9; i++)
  {
    CH455G_SCL_H;
    CH455G_Delay();
    CH455G_SCL_L;
    CH455G_Delay();
  }

  /* 发停止条件：SCL 高期间 SDA 上升沿，确保总线回到空闲 */
  CH455G_SCL_L;
  CH455G_SDA_OUT();
  CH455G_SDA_L;
  CH455G_Delay();
  CH455G_SCL_H;
  CH455G_Delay();
  CH455G_SDA_H;
  CH455G_Delay();
}

/**
  * @brief  初始化 GPIO + 设置系统参数（7 段模式 + 亮度 8/8 + 使能）
  * @note   CH455G 为 SOP16 无 INT# 引脚，必须使用 7 段模式，
  *         此时 SEG7 引脚用作按键中断输出
  * @param  无
  * @retval 无
  */
void CH455G_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;

  /* 开启 GPIO 时钟 */
  RCC_AHBPeriphClockCmd(CH455G_SCL_GPIO_CLK | CH455G_SDA_GPIO_CLK, ENABLE);

  /* SCL：推挽输出 */
  GPIO_InitStructure.GPIO_Pin   = CH455G_SCL_GPIO_PIN;
  GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_OUT;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
  GPIO_Init(CH455G_SCL_GPIO_PORT, &GPIO_InitStructure);

  /* SDA：开漏输出带上拉（读时切输入） */
  GPIO_InitStructure.GPIO_Pin   = CH455G_SDA_GPIO_PIN;
  GPIO_InitStructure.GPIO_OType = GPIO_OType_OD;
  GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_UP;
  GPIO_Init(CH455G_SDA_GPIO_PORT, &GPIO_InitStructure);

  /* 空闲电平：SCL/SDA 均为高 */
  CH455G_SCL_H;
  CH455G_SDA_OUT();
  CH455G_SDA_H;

  /* 总线释放：确保 CH455 处于空闲接收态（上电后首次通信前执行） */
  CH455G_BusRelease();

  /* 7 段模式 + 亮度 8/8 + 显示/键盘使能 */
  CH455G_WriteCmd(CH455G_CMD_SYS_PARAM, CH455G_SYS_7SEG_FULL);

  /* 清屏 */
  CH455G_Clear();
}

/**
  * @brief  配置 PC3 为 EXTI 下降沿中断（SEG7 按键中断，低电平有效）
  * @param  无
  * @retval 无
  */
void CH455G_INT_Config(void)
{
  GPIO_InitTypeDef GPIO_InitStructure;
  EXTI_InitTypeDef EXTI_InitStructure;
  NVIC_InitTypeDef NVIC_InitStructure;

  /* 开启 GPIO 与 SYSCFG 时钟 */
  RCC_AHBPeriphClockCmd(CH455G_INT_GPIO_CLK, ENABLE);
  RCC_APB2PeriphClockCmd(RCC_APB2Periph_SYSCFG, ENABLE);

  /* PC3：浮空输入（SEG7 为开漏输出，需外部/内部上拉） */
  GPIO_InitStructure.GPIO_Pin  = CH455G_INT_GPIO_PIN;
  GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN;
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_UP;
  GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
  GPIO_Init(CH455G_INT_GPIO_PORT, &GPIO_InitStructure);

  /* 选择 EXTI 信号源：PC3 */
  SYSCFG_EXTILineConfig(CH455G_INT_EXTI_PORTSOURCE, CH455G_INT_EXTI_PINSOURCE);

  /* EXTI 中断配置：下降沿（SEG7 低电平有效） */
  EXTI_InitStructure.EXTI_Line      = CH455G_INT_EXTI_LINE;
  EXTI_InitStructure.EXTI_Mode      = EXTI_Mode_Interrupt;
  EXTI_InitStructure.EXTI_Trigger   = EXTI_Trigger_Falling;
  EXTI_InitStructure.EXTI_LineCmd   = ENABLE;
  EXTI_Init(&EXTI_InitStructure);

  /* NVIC 配置 */
  NVIC_InitStructure.NVIC_IRQChannel         = CH455G_INT_EXTI_IRQ;
  NVIC_InitStructure.NVIC_IRQChannelPriority = 2;
  NVIC_InitStructure.NVIC_IRQChannelCmd      = ENABLE;
  NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  加载字数据命令：将数据写入指定 DIG 的数据寄存器
  * @param  dig：DIG0~DIG3（0~3）
  * @param  data：8 位字数据，位 0~6 对应 SEG0~SEG6，位=1 点亮
  * @retval 无
  */
void CH455G_WriteData(uint8_t dig, uint8_t data)
{
  uint8_t cmd1;
  switch (dig & 0x03)
  {
    case 0: cmd1 = CH455G_CMD_DIG0; break;
    case 1: cmd1 = CH455G_CMD_DIG1; break;
    case 2: cmd1 = CH455G_CMD_DIG2; break;
    default: cmd1 = CH455G_CMD_DIG3; break;
  }
  s_led[dig & 0x03] = data;
  CH455G_WriteCmd(cmd1, data);
}

/**
  * @brief  控制单颗 LED 亮灭
  * @param  dig：DIG0~DIG3（0~3，公共负极）
  * @param  seg：SEG0~SEG6（0~6，公共正极）
  * @param  on：1=点亮，0=熄灭
  * @retval 无
  */
void CH455G_SetLed(uint8_t dig, uint8_t seg, uint8_t on)
{
  uint8_t data;

  if ((dig > 3) || (seg > 6))
  {
    return;
  }
  data = s_led[dig];
  if (on)
  {
    data |= (uint8_t)(1U << seg);
  }
  else
  {
    data &= (uint8_t)~(1U << seg);
  }
  CH455G_WriteData(dig, data);
}

/**
  * @brief  按物理位置点亮第 idx 颗 LED（idx = 0~27）
  * @note   物理布局 2 行×14 列：idx = 列×2 + (行-1)，
  *         即按列从左到右、每列上行→下行顺序排列
  * @param  idx：0~27
  * @retval 无
  */
void CH455G_LedOn(uint8_t idx)
{
  if (idx >= 28)
  {
    return;
  }
  CH455G_SetLed(s_led_dig_map[idx], s_led_seg_map[idx], 1);
}

/**
  * @brief  清除全部 LED（4 个数据寄存器写 0）
  * @param  无
  * @retval 无
  */
void CH455G_Clear(void)
{
  uint8_t i;
  for (i = 0; i < 4; i++)
  {
    CH455G_WriteData(i, 0);
  }
}

/**
  * @brief  设置显示亮度
  * @param  level：1~8（1/8~8/8 占空比，8 为最亮默认）
  * @retval 无
  */
void CH455G_SetBrightness(uint8_t level)
{
  uint8_t cmd2;

  if (level > 8)
  {
    level = 8;
  }
  /* INTENS：001B~111B = 1/8~7/8，000B = 8/8（最亮） */
  if (level == 8)
  {
    cmd2 = 0x09;   /* INTENS=000 */
  }
  else
  {
    cmd2 = (uint8_t)(0x09 | (level << 4));  /* INTENS=level */
  }
  CH455G_WriteCmd(CH455G_CMD_SYS_PARAM, cmd2);
}

/**
  * @brief  随机点亮 2 颗 LED（28 颗中随机选两颗）
  * @param  无
  * @retval 无
  */
void CH455G_RandomLight2(void)
{
  uint8_t pos1, pos2;

  /* 0~27 对应物理序号（按列从左到右、每列上行→下行） */
  pos1 = (uint8_t)(CH455G_Rng() % 28);
  pos2 = (uint8_t)(CH455G_Rng() % 28);
  if (pos1 == pos2)
  {
    pos2 = (uint8_t)((pos2 + 1) % 28);  /* 保证两颗不同 */
  }

  /* 先熄灭全部，再点亮两颗 */
  CH455G_Clear();
  CH455G_LedOn(pos1);
  CH455G_LedOn(pos2);
}

/**
  * @brief  读取按键代码命令（读操作；读取后 CH455 恢复 SEG7/INT# 高电平）
  * @param  无
  * @retval 按键代码：位 6=1 按下 / =0 释放；位 5~0 为扫描码
  */
uint8_t CH455G_ReadKey(void)
{
  uint8_t key;

  CH455G_Start();
  CH455G_WriteByte(CH455G_CMD_READ_KEY);
  key = CH455G_ReadByte();
  CH455G_Stop();
  return key;
}

/**
  * @brief  EXTI3 中断处理：读取按键代码并保存事件
  * @note   由 app/hk32f030m_it.c 的 EXTI3_IRQHandler 调用
  * @param  无
  * @retval 无
  */
void CH455G_EXTI_Handler(void)
{
  if (EXTI_GetITStatus(CH455G_INT_EXTI_LINE) != RESET)
  {
    /* 读按键代码（读操作后 SEG7 恢复高电平，中断自动清除） */
    // printf("int trigger\n");
    s_key_event = CH455G_ReadKey();
    /* 清除 EXTI 中断标志 */
    EXTI_ClearITPendingBit(CH455G_INT_EXTI_LINE);
  }
}

/**
  * @brief  获取按键事件（非阻塞，主循环轮询）
  * @param  无
  * @retval 0=无按键事件；否则为按键代码
  */
uint8_t CH455G_GetKeyEvent(void)
{
  uint8_t key = s_key_event;
  s_key_event = 0;
  return key;
}

/**
  * @brief  CH455G 自检：循环测试写/读链路是否正常
  * @note   写链路：LED 全亮→全灭→DIG0~3 逐位点亮（肉眼观察 28 颗 LED）
  *         读链路：连续读按键代码打印返回值；随后提示按键，轮询 5s
  *         判断：
  *           - LED 不亮 → 写命令未生效（SCL/SDA 时序或 CH455 未响应）
  *           - 读回值恒定且按键不变 → 读链路断（SDA 读不到数据）
  *           - 按键返回对应键码 → 读写链路均正常
  * @note   自检会阻塞调用者约 8 秒；测试中读操作会清除 SEG7 中断，
  *         测试结束后 EXTI 中断机制恢复正常
  * @param  无
  * @retval 无
  */
void CH455G_SelfTest(void)
{
  uint8_t i;
  uint8_t key;

  /* ⚠️ RTT 上行缓冲仅 256B：打印必须精简，否则缓冲溢出吞掉输出 */
  printf("\r\n[CH455G] self-test\r\n");

  /* ---- [1] 写链路：按物理顺序逐颗点亮（idx 0→27，每颗 300ms） ---- */
  printf("[W] physical scan 0..27 (300ms each)...\r\n");
  for (i = 0; i < 28; i++)
  {
    CH455G_Clear();
    CH455G_LedOn(i);
    printf("%u,", (unsigned int)i);
    delay_ms(300);
  }
  CH455G_Clear();
  printf("\r\n");

  /* ---- [2] 写链路诊断：全亮分两行（idx 偶=行1, 奇=行2） ---- */
  printf("[W] row1 (even idx) 1s...\r\n");
  CH455G_Clear();
  for (i = 0; i < 28; i += 2)
  {
    CH455G_LedOn(i);
  }
  delay_ms(1000);
  CH455G_Clear();

  printf("[W] row2 (odd idx) 1s...\r\n");
  for (i = 1; i < 28; i += 2)
  {
    CH455G_LedOn(i);
  }
  delay_ms(1000);
  CH455G_Clear();

  /* 28 颗全亮（LedOn 方式，与 row1/row2 等效的软件路径） */
  printf("[W] all-28 via LedOn 1s...\r\n");
  for (i = 0; i < 28; i++)
  {
    CH455G_LedOn(i);
  }
  delay_ms(1000);
  CH455G_Clear();

  /* 全亮确认：4 个 DIG 同时亮，应看到 28 颗 */
  printf("[W] all-ON 0x7F 1s...\r\n");
  for (i = 0; i < 4; i++)
  {
    CH455G_WriteData(i, 0x7F);
  }
  delay_ms(1000);
  CH455G_Clear();

  /* 低亮度全亮：验证是否电流问题（4/8 亮度，电流减半） */
  printf("[W] all-ON 0x7F @brightness 4/8 1s...\r\n");
  CH455G_SetBrightness(4);
  for (i = 0; i < 4; i++)
  {
    CH455G_WriteData(i, 0x7F);
  }
  delay_ms(1000);
  CH455G_Clear();
  CH455G_SetBrightness(8);   /* 恢复 8/8 */

  printf("[W] done\r\n");

  /* ---- [2] 读链路：连续读 4 次打印返回值（一行） ---- */
  printf("[R]");
  for (i = 0; i < 4; i++)
  {
    key = CH455G_ReadKey();
    printf(" %02X", (unsigned int)key);
    delay_ms(200);
  }
  printf("\r\n");

  /* ---- [3] 按键测试：等待按键按下（按任意键后打印键码并结束） ---- */
  printf("[K] press ANY key now (waiting)...\r\n");
  {
    uint32_t wait_ms = 300000;   /* 最长等 30s */
    while (wait_ms > 0)
    {
      key = CH455G_ReadKey();
      if (key & 0x40)   /* 位6=1 → 按下 */
      {
        printf("  [OK] KEY=0x%02X pressed\r\n", (unsigned int)key);
        break;
      }
      delay_ms(10);
      wait_ms -= 10;
    }
    if (wait_ms == 0)
    {
      printf("  [FAIL] no key in 30s (idle code=0x%02X)\r\n", (unsigned int)key);
    }
  }

  printf("[CH455G] done\r\n");
}

/*********************************************END OF FILE**********************/
