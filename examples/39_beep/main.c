/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   39_beep —— 蜂鸣器（BEEP）例程
  * @note    移植自原厂 HK32F030M 例程，原路径：
  *          reference/app_hk32-master/app_hk32f030m/project/13 BEEP/src/main.c
  *
  *          仅使用 SDK sdk/hklib 与本地 BSP（bsp_usart/bsp_debug），
  *          不包含原厂 device/stdlib/CMSIS/conf/启动文件。
  *
  *          功能：串口/RTT 打印 "beep test" 后初始化 BEEP 并持续鸣叫；
  *          引脚 PD1（AF6），时钟源 LSI，分频 BEEP_Prescaler_32，TRGO 使能。
  ******************************************************************************
  */

#include "main.h"
#include "beep.h"
#include "bsp_usart.h"
#include "bsp_debug.h"

int main(void)
{
    USART_Config();                     /* SDK BSP：USART1 PA3/PD6，115200 */

    printf("beep test\r\n");

    HKBEEP_Init();                      /* BEEP：LSI + PD1(AF6) + 32 分频 */

    while (1)
    {
        __NOP();
    }
}
