/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   36_flash_program_test —— 内部 Flash 字节编程/擦除读写测试
  * @note    移植自原厂 HK32F030M 例程，原路径：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          4 Flash program_Erase test/1_FLASH_WriteAndRead_byte/src/main.c
  *
  *          仅使用 SDK sdk/hklib 与本地 BSP（bsp_usart/bsp_debug/bsp_delay），
  *          不包含原厂 device/stdlib/CMSIS/conf/启动文件。
  *
  *          功能：从 FLASH_OP_ADDR(0x08001200) 起循环执行
  *                擦除 → 按字节编程 → 回读，串口/RTT 打印过程与结果，
  *                LED(PC7) 每轮翻转一次。
  ******************************************************************************
  */

#include "main.h"
#include "bsp_usart.h"
#include "bsp_debug.h"
#include "bsp_delay.h"

/* ------------------------- 原厂宏定义（保持原名/原值） --------------------- */
#define FLASH_ADDRESS       0x08001200      /* 原厂保留定义（本文件未直接使用） */
#define FLASH_SIZE          0xE00           /* 测试区总长度 */
#define PAGE_SIZE           0x80            /* 页大小（擦除粒度，128 字节） */

#define FLASH_OP_ADDR       0x08001200u     /* 测试区起始地址 */

/* ------------------------- LED：PC7（与原厂一致） --------------------- */
#define LED_PORT            GPIOC
#define LED_PIN             GPIO_Pin_7
#define LED_CLK             RCC_AHBPeriph_GPIOC

typedef union
{
    uint32_t u32Data;
    uint8_t  u8Data[4];
} DATABUF;

DATABUF  DataBuf;
uint16_t Flash_addr = 0;

static void ledGpioInit(void);
static void ledGpioToggle(void);
static void softWareDelay(void);

/**
  * @brief  擦除指定地址所在页（仅当地址按 PAGE_SIZE 对齐时才执行擦除）
  * @param  FlashAddress: 目标页地址（须在测试区内且页对齐）
  * @retval 无
  */
void Erase_Flash(uint32_t FlashAddress)
{
    FLASH_Status status = FLASH_ERROR_PROGRAM;

    if ((FlashAddress % PAGE_SIZE) == 0x00)
    {
        FLASH_Unlock();
        status = FLASH_ErasePage(FlashAddress);
        CLEAR_BIT(FLASH->CR, FLASH_CR_PER);  /* 原厂：擦除后清 PER 位 */
        FLASH_Lock();

        if (status == FLASH_COMPLETE)
        {
            printf("Flash_Erase ok ");
        }
        else
        {
            printf("Flash_Erase Fail ");
        }
    }
}

/**
  * @brief  按字节编程 Flash（不在此函数内擦除，需先调用 Erase_Flash）
  * @param  FlashAddress: 目标地址
  * @param  WriteBuff: 待写数据缓冲区
  * @param  Size: 写入字节数
  * @retval 无
  */
void Write_Flash(uint32_t FlashAddress, uint8_t *WriteBuff, uint16_t Size)
{
    uint16_t j;

    FLASH_Unlock();
    for (j = 0; j < Size; j += 1)
    {
        FLASH_ProgramByte(FlashAddress + (uint32_t)j, WriteBuff[j]);
    }
    FLASH_Lock();
}

/**
  * @brief  以 32 位字方式回读 Flash
  * @param  Addr: 目标地址
  * @retval 读到的 32 位数据
  */
uint32_t FlashRead(uint32_t Addr)
{
    return *(__IO uint32_t *)Addr;
}

/**
  * @brief  写出一个 32 位数据：打印 offset/擦除地址 → 擦除 → 写 4 字节
  * @retval 无
  */
void Flash_WriteData(void)
{
    printf("Flash_offset:%03x ", (unsigned int)Flash_addr);
    printf(",Flash_Erase:%08x ", (unsigned int)(FLASH_OP_ADDR + Flash_addr));
    Erase_Flash(FLASH_OP_ADDR + Flash_addr);

    printf(",Write Data:%d ", (int)DataBuf.u32Data);
    Write_Flash(FLASH_OP_ADDR + Flash_addr, &DataBuf.u8Data[0], 4);
}

/**
  * @brief  回读当前 offset 处的 32 位数据，然后偏移 +4 字节（满 FLASH_SIZE 回绕）
  * @retval 无
  */
void Flash_ReadData(void)
{
    printf(",Read Flash Addr:%08x,Data:%d\r\n\r\n",
           (unsigned int)(FLASH_OP_ADDR + Flash_addr),
           (int)FlashRead(FLASH_OP_ADDR + Flash_addr));

    Flash_addr += 0x04;                 /* 原厂注释参考值：0x80 */
    if (Flash_addr >= FLASH_SIZE)
    {
        Flash_addr = 0;
    }
}

int main(void)
{
    ledGpioInit();
    USART_Config();                     /* SDK BSP：USART1 PA3/PD6，115200 */

    printf("Flash Program / Erase by Byte test\r\n");
    printf("Flash_addr:%08x\r\n", (unsigned int)FLASH_OP_ADDR);

    while (1)
    {
        ledGpioToggle();
        softWareDelay();

        DataBuf.u32Data++;
        Flash_WriteData();
        Flash_ReadData();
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
  * @brief  软件忙等延时（与原厂一致，约数百毫秒量级，取决于主频）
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
