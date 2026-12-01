/**
  ******************************************************************************
  * @file    beep.c
  * @brief   HK32F030M 蜂鸣器（BEEP）初始化：LSI 时钟 + PD1(AF6) + 32 分频
  * @note    移植自原厂例程：
  *          reference/app_hk32-master/app_hk32f030m/project/13 BEEP/src/beep.c
  *          底层 API 全部来自 SDK sdk/hklib（hk32f030m_beep.c / rcc / gpio）。
  *
  *          与原厂差异：
  *          - 原厂未初始化 BEEP_TRGOPrescaler 字段即调用 BEEP_Init()，
  *            会向 CFGR[4:3] 写入未初始化栈值（SDK 的 BEEP_Init 还会先
  *            assert_param(IS_BEEP_TRGO_PRESCALER)）；本移植显式赋复位默认值
  *            BEEP_TRGO_Prescaler_128。
  *          - 原厂 make 逻辑不变：使能 BEEP 时钟、PD1 复用 AF6、
  *            LSI(128kHz) 作为 BEEP 时钟源、32 分频、TRGO 使能。
  ******************************************************************************
  */

#include "beep.h"
#include "hk32f030m_beep.h"

/**
  * @brief  蜂鸣器初始化（持续发声）
  * @note   时钟源 LSI（sdk/include/hk32f030m_conf.h 中 LSI_VALUE=128000Hz），
  *         BEEP 分频 32，输出引脚 PD1（AF6）
  * @retval 无
  */
void HKBEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    BEEP_InitTypeDef BEEP_InitStructure;

    /* 1. 使能 BEEP 外设时钟（APB1）与 GPIOD 端口时钟（AHB） */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_BEEPER, ENABLE);
    RCC_AHBPeriphClockCmd(RCC_AHBPeriph_GPIOD, ENABLE);

    /* 2. 使能 LSI 并等待稳定（BEEP 时钟源） */
    RCC_LSICmd(ENABLE);
    while (!(RCC->CSR & RCC_CSR_LSIRDY))
    {
    }

    /* 3. PD1 复用为 BEEP 输出（AF6，与原厂一致） */
    GPIO_PinAFConfig(GPIOD, GPIO_PinSource1, GPIO_AF_6);

    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_AF;
    GPIO_InitStructure.GPIO_OType = GPIO_OType_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_InitStructure.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_1;
    GPIO_Init(GPIOD, &GPIO_InitStructure);

    /* 4. BEEP 参数：LSI 时钟、32 分频、TRGO 使能 */
    BEEP_InitStructure.BEEP_Prescaler     = BEEP_Prescaler_32;
    BEEP_InitStructure.BEEP_Clock         = BEEP_CLOCK_LSI;
    BEEP_InitStructure.BEEP_TRGOPrescaler = BEEP_TRGO_Prescaler_128; /* 原厂遗漏，补复位默认值 */
    BEEP_InitStructure.BEEP_TRGOCmd       = ENABLE;
    BEEP_Init(&BEEP_InitStructure);

    /* 5. 启动 BEEP */
    BEEP_Cmd(ENABLE);
}

/**
  * @brief  运行中修改 BEEP 分频值（对应原厂 SetPrescaler）
  * @param  BEEP_Prescaler: BEEP_Prescaler_16/32/64/128
  * @retval 无
  */
void SetPrescaler(uint8_t BEEP_Prescaler)
{
    BEEP_SetPrescaler(BEEP_Prescaler);
}
