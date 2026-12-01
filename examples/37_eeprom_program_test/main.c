/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   37_eeprom_program_test —— 内部 EEPROM 按字节擦除/编程/回读测试
  * @note    移植自原厂 HK32F030M 例程，原路径：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          5 E2 program_Erase Test/EEPROM/1_EEPROM_WriteAndRead_byte/
  *
  *          仅使用 SDK sdk/hklib 与本地 BSP（bsp_usart/bsp_debug/bsp_delay），
  *          不包含原厂 device/stdlib/CMSIS/conf/启动文件。
  *
  *          功能：首次运行在 EEPROM 偏移 0 写入初始化标志 0x19，并在前/后
  *          各 30 字节写入测试数据；复位后检测到该标志则打印 PASS 与数据，
  *          否则重新初始化。LED(PC7) 循环翻转。
  *
  *          与原厂的差异（原厂瑕疵修正，详见 NOTES.md 第四节）：
  *          1) 数据段写入从偏移 1 开始，避免覆盖偏移 0 的初始化标志；
  *          2) 尾部数据写入偏移由 EE_SIZE-i（i=0 时 448 越界）改为 EE_SIZE-1-i；
  *          3) 原厂 if(i == 0) 的尾部写入分支（恒不成立）按原意修正为 i==30。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_debug.h"
#include "bsp_delay.h"
#include "eeprom.h"

#define EEPROM_INIT_FLAG    0x19            /* EEPROM 初始化标志（原厂值） */

/* ------------------------- LED：PC7（与原厂一致） --------------------- */
#define LED_PORT            GPIOC
#define LED_PIN             GPIO_Pin_7
#define LED_CLK             RCC_AHBPeriph_GPIOC

static void ledGpioInit(void);
static void ledGpioToggle(void);
static void softWareDelay(void);

int main(void)
{
    uint16_t i;
    uint8_t  eeprom_init_flag;

    ledGpioInit();
    USART_Config();                         /* SDK BSP：USART1 PA3/PD6，115200 */

    /* 原厂：USART_SendStringLen((uint8_t *)"this is a Test!\r\n", strlen(...))；
       -nostdlib 环境下不用 strlen，直接 printf */
    printf("this is a Test!\r\n");

    if (1 == EEPROM_ReadByte(0, &eeprom_init_flag))
    {
        if (EEPROM_INIT_FLAG == eeprom_init_flag)
        {
            printf("EEPROM init flag check: PASS!\r\n");
            printf("Data in EEPROM:\r\n");

            /* 前 30 字节（偏移 0 为初始化标志，1~29 为测试数据） */
            for (i = 0; i < 30; i++)
            {
                if (1 == EEPROM_ReadByte((uint32_t)i, &eeprom_init_flag))
                {
                    printf("offset_address: %d, data: %d\r\n",
                           (int)i, (int)eeprom_init_flag);
                }
            }

            /* 尾部 30 字节（447 ~ 418） */
            for (i = 0; i < 30; i++)
            {
                int offset = HK32F030M_EE_SIZE - 1 - (int)i;

                if (1 == EEPROM_ReadByte((uint32_t)offset, &eeprom_init_flag))
                {
                    printf("offset_address: %d, data: %d\r\n",
                           offset, (int)eeprom_init_flag);
                }
            }
        }
        else
        {
            printf("EEPROM need init...\r\n");
            if (1 == EEPROM_WriteByte(0, EEPROM_INIT_FLAG))
            {
                printf("EEPROM init flag write success!\r\n");

                /* 数据段从偏移 1 开始，保留偏移 0 的初始化标志 */
                for (i = 1; i < 30; i++)
                {
                    if (0 == EEPROM_WriteByte((uint32_t)i, (uint8_t)i))
                    {
                        printf("EEPROM data write fail!\r\n");
                        break;
                    }
                }

                if (i == 30)
                {
                    /* 尾部数据（偏移 447 ~ 418） */
                    for (i = 0; i < 30; i++)
                    {
                        int offset = HK32F030M_EE_SIZE - 1 - (int)i;

                        if (0 == EEPROM_WriteByte((uint32_t)offset, (uint8_t)i))
                        {
                            printf("EEPROM data write fail!\r\n");
                            break;
                        }
                    }

                    if (i == 30)
                    {
                        printf("EEPROM data write success, please reset mcu to check!\r\n");
                    }
                }
            }
            else
            {
                printf("EEPROM init flag write fail!\r\n");
            }
        }
    }

    while (1)
    {
        ledGpioToggle();
        softWareDelay();
    }
}

/**
  * @brief  LED(PC7) 推挽输出初始化
  */
static void ledGpioInit(void)
{
    GPIO_InitTypeDef m_gpio;

    RCC_AHBPeriphClockCmd(LED_CLK, ENABLE);

    m_gpio.GPIO_Mode  = GPIO_Mode_OUT;
    m_gpio.GPIO_OType = GPIO_OType_PP;
    m_gpio.GPIO_Pin   = LED_PIN;
    m_gpio.GPIO_PuPd  = GPIO_PuPd_NOPULL;
    m_gpio.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(LED_PORT, &m_gpio);
}

/**
  * @brief  LED 翻转
  */
static void ledGpioToggle(void)
{
    LED_PORT->ODR ^= LED_PIN;
}

/**
  * @brief  软件忙等延时（与原厂一致）
  */
static void softWareDelay(void)
{
    uint16_t i;
    uint16_t j;

    for (i = 0; i < 500; i++)
    {
        for (j = 0; j < 1000; j++)
        {
            __NOP();
        }
    }
}
