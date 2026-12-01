/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   38_uid_64bit —— 读取并打印芯片 64 位唯一 ID（UID）
  * @note    移植自原厂 HK32F030M 例程，原路径：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          7 64BIT_UID/64BIT_UID/src/main.c
  *
  *          仅使用 SDK sdk/hklib 与本地 BSP（bsp_usart/bsp_debug/bsp_delay），
  *          不包含原厂 device/stdlib/CMSIS/conf/启动文件。
  *
  *          功能：每 500ms 通过 Sys_GetDevice64BitUID() 读取 64 位 UID
  *          （2 个 32 位字），经 USART1/RTT 以 0x%08x 形式打印。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_debug.h"
#include "bsp_delay.h"

uint32_t DeviceUID[2] = {0};

/**
  * @brief  读取 64 位 UID（低/高 32 位）并打印
  * @note   Sys_GetDevice64BitUID() 由 sdk/hklib/src/hk32f030m_flash.c 提供，
  *         内部读取 UID_BASE 的 UID[0]/UID[1]
  */
void Get64BIT_UID(void)
{
    Sys_GetDevice64BitUID(&DeviceUID[0]);

    printf("DeviceUID UID[0]:0x%08x\r\n", (unsigned int)DeviceUID[0]);
    printf("DeviceUID UID[1]:0x%08x\r\n", (unsigned int)DeviceUID[1]);
}

int main(void)
{
    USART_Config();                     /* SDK BSP：USART1 PA3/PD6，115200 */
    delay_init();                       /* SysTick 1ms 时基（bsp_delay） */

    printf("\r\nMainloop--\r\n64BIT_UID Test\r\n");

    while (1)
    {
        /* 原厂为两层空 for 循环延时；此处改用 bsp_delay 的毫秒级精确延时 */
        delay_ms(500);
        Get64BIT_UID();
    }
}
