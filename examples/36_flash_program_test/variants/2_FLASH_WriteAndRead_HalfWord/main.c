/**
  ******************************************************************************
  * @file    main.c
  * @brief   36_flash_program_test 的变体：内部 Flash 半字（16 位）编程/擦除测试
  * @note    移植自原厂例程：
  *          reference/app_hk32-master/app_hk32f030m/project/
  *          4 Flash program_Erase test/2_FLASH_WriteAndRead_HalfWord/src/main.c
  *
  *          【注意】本文件位于 variants/ 子目录，xmake 的 sdk_firmware() 只收集
  *          例程目录顶层 *.c，因此默认不参与编译，仅作变体参考源码保留。
  *          如需使用该变体：用本文件替换上一级目录的 main.c 后重新构建即可
  *          （include 路径、BSP 文件均复用上一级目录）。
  *
  *          与字节版差异：
  *          1) Write_Flash 以 2 字节为步长调用 FLASH_ProgramHalfWord；
  *          2) Flash_ReadData 每轮回读后偏移 +0x40（原厂注释值）。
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
  * @brief  按半字（16 位）编程 Flash，每次取缓冲区相邻 2 字节组成半字
  * @param  FlashAddress: 目标地址（须 2 字节对齐）
  * @param  WriteBuff: 待写数据缓冲区
  * @param  Size: 写入字节数
  */
void Write_Flash(uint32_t FlashAddress, uint8_t *WriteBuff, uint16_t Size)
{
    uint16_t j;

    FLASH_Unlock();
    for (j = 0; j < Size; j += 2)
    {
        uint16_t half_word = (uint16_t)WriteBuff[j] |
                             ((uint16_t)WriteBuff[j + 1] << 8);
        FLASH_ProgramHalfWord(FlashAddress + (uint32_t)j, half_word);
    }
    FLASH_Lock();
}

/**
  * @brief  以 32 位字方式回读 Flash
  */
uint32_t FlashRead(uint32_t Addr)
{
    return *(__IO uint32_t *)Addr;
}

/**
  * @brief  写出一个 32 位数据：打印 offset/擦除地址 → 擦除 → 写 4 字节（2 个半字）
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
  * @brief  回读当前 offset 处的 32 位数据，然后偏移 +0x40（原厂半字版步长）
  */
void Flash_ReadData(void)
{
    printf(",Read Flash Addr:%08x,Data:%d\r\n\r\n",
           (unsigned int)(FLASH_OP_ADDR + Flash_addr),
           (int)FlashRead(FLASH_OP_ADDR + Flash_addr));

    Flash_addr += 0x40;
    if (Flash_addr >= FLASH_SIZE)
    {
        Flash_addr = 0;
    }
}

int main(void)
{
    ledGpioInit();
    USART_Config();

    printf("Flash Program / Erase by HalfWord test\r\n");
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

static void ledGpioToggle(void)
{
    LED_PORT->ODR ^= LED_PIN;
}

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
