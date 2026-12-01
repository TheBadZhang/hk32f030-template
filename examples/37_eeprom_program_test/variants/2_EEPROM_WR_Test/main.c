/**
  ******************************************************************************
  * @file    main.c
  * @brief   37_eeprom_program_test 的变体：EEPROM 整片反复擦除/写入/回读校验
  * @note    移植自原厂例程：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          5 E2 program_Erase Test/EEPROM/2_EEPROM_WR_Test/src/main.c
  *          原厂用途：高低温 / 不同电压下对 EEPROM 做耐久测试，每次整片擦写
  *          448 字节并逐字节回读，出错立即停止并打印首个出错偏移。
  *
  *          【注意】本文件位于 variants/ 子目录，xmake 的 sdk_firmware() 只收集
  *          例程目录顶层 *.c，因此默认不参与编译，仅作变体参考源码保留。
  *          如需使用该变体：用本文件替换上一级目录的 main.c 后重新构建即可
  *          （eeprom.c/h、BSP 文件均复用上一级目录）。
  *
  *          与原厂的适配：串口改用 bsp_usart/bsp_debug；`__nop()` → `__NOP()`；
  *          `%0x02x` 笔误改为 `%02x`；删除无用的 a/b/c 常量数组。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_debug.h"
#include "eeprom.h"

#define EEPROM_INIT_FLAG    0x3a            /* 原厂定义（本变体未使用） */

/* ------------------------- LED：PC7（与原厂一致） --------------------- */
#define LED_PORT            GPIOC
#define LED_PIN             GPIO_Pin_7
#define LED_CLK             RCC_AHBPeriph_GPIOC

static void ledGpioInit(void);
static void ledGpioToggle(void);

uint32_t EraseCnt = 0;
uint8_t  errorFlag = 0;

int main(void)
{
    uint16_t i;
    uint8_t  data_ee;
    uint8_t  read_data;

    ledGpioInit();
    USART_Config();                         /* SDK BSP：USART1 PA3/PD6，115200 */

    printf("******************************\r\n");
    printf("**** this is a test for eeprom!\r\n");
    printf("**** author: veiko.c\r\n");
    printf("**** date: 20200204\r\n");
    printf("******************************\r\n\r\n");

    while ((EraseCnt <= 0xfffffffeul) && (errorFlag == 0))
    {
        if ((EraseCnt % 2) != 0)
        {
            data_ee = 0x55;
        }
        else
        {
            data_ee = 0xFF;
        }
        printf("eeprom erase cnt = %u, and will write all-0x%02X to eeprom!\r\n",
               (unsigned int)EraseCnt, (unsigned int)data_ee);

        for (i = 0; i < HK32F030M_EE_SIZE; i++)
        {
            if (1 != EEPROM_WriteByte((uint32_t)i, data_ee))
            {
                errorFlag = 1;
                printf("  write error and the offset address is: %d!\r\n", (int)i);
                break;
            }
        }

        if (errorFlag == 0)
        {
            printf("  erase and write done!\r\n");
        }

        if (errorFlag == 0)
        {
            for (i = 0; i < HK32F030M_EE_SIZE; i++)
            {
                if (1 != EEPROM_ReadByte((uint32_t)i, &read_data))
                {
                    errorFlag = 1;
                }

                if (read_data != data_ee)
                {
                    errorFlag = 1;
                }

                if (errorFlag == 1)
                {
                    printf("  read check error and the offset address is: %d, the data is: %02x!\r\n",
                           (int)i, (unsigned int)read_data);
                    break;
                }
            }
        }

        if (errorFlag == 0)
        {
            printf("  read check pass!\r\n");
        }

        EraseCnt++;
        ledGpioToggle();
    }

    while (1)
    {
        __NOP();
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
