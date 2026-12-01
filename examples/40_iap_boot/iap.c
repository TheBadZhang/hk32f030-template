/**
  ******************************************************************************
  * @file    iap.c
  * @author  HK32F030M_SDK
  * @brief   IAP BOOT 核心实现：APP 校验/跳转、内部 FLASH 编程、串口升级协议
  * @note    移植自原厂参考工程（仅取"双区跳转"骨架，升级协议为本 SDK 重新实现）：
  *            HK32F030M_SDK\reference\app_hk32-master\app_hk32f030m\project\
  *              18 IAP_withoutApp_boot\  （APP 基址 0x08001000，与本例一致）
  *              19_IAP_withboot_App\     （FLASH->INT_VEC_OFFSET 重映射写法）
  *          原厂工程只有 LED 闪烁 + __set_MSP 跳转演示，没有串口/EEPROM 升级
  *          逻辑，因此升级命令处理、EEPROM 标志、CRC 校验均为本 SDK 新写。
  *          仅依赖 sdk\hklib（FLASH/EEPROM/RCC 库）与例程自带 BSP。
  *
  * @note    BOOT 区只有 4KB，因此串口提示使用最短字符串并直接走 bsp_usart，
  *          不链接 printf（见 NOTES.md 体积说明）。
  ******************************************************************************
  */
#include "iap.h"
#include "bsp_usart.h"
#include "bsp_delay.h"

/* 本次升级会话状态（START 成功后有效） */
static uint32_t s_image_len;    /* 镜像总长度 */
static uint32_t s_image_off;    /* 已写入长度（必须顺序递增） */
static uint16_t s_image_crc;    /* 主机给出的镜像 CRC16 */
static uint8_t  s_data_buf[IAP_DATA_MAX];

/*==============================================================================
 *                              串口打印辅助
 *============================================================================*/
void iap_puts(const char *str)
{
    while (*str != '\0')
    {
        Usart_SendByte(DEBUG_USARTx, (uint8_t)(*str));
        str++;
    }
}

/*==============================================================================
 *                          EEPROM 升级请求标志
 *============================================================================*/
int iap_upgrade_flag_get(void)
{
    if (*(__IO uint8_t *)(IAP_EEPROM_FLAG_ADDR + 0U) != IAP_EEPROM_FLAG_MAGIC0)
    {
        return 0;
    }
    if (*(__IO uint8_t *)(IAP_EEPROM_FLAG_ADDR + 1U) != IAP_EEPROM_FLAG_MAGIC1)
    {
        return 0;
    }
    if (*(__IO uint8_t *)(IAP_EEPROM_FLAG_ADDR + 2U) != IAP_EEPROM_FLAG_MAGIC2)
    {
        return 0;
    }
    if (*(__IO uint8_t *)(IAP_EEPROM_FLAG_ADDR + 3U) != IAP_EEPROM_FLAG_MAGIC3)
    {
        return 0;
    }
    return 1;
}

/* 清除标志：硬件 EEPROM 无"页擦除"，先擦字节再写 0（擦除后为随机值） */
int iap_upgrade_flag_clear(void)
{
    FLASH_Status status;

    FLASH_Unlock();
    status = EEPROM_EraseByte(IAP_EEPROM_FLAG_ADDR);
    if (status == FLASH_COMPLETE)
    {
        status = EEPROM_ProgramByte(IAP_EEPROM_FLAG_ADDR, 0x00U);
    }
    FLASH_Lock();

    return (status == FLASH_COMPLETE) ? 0 : -1;
}

/*==============================================================================
 *                          APP 镜像校验与跳转
 *============================================================================*/
uint32_t iap_app_stack(void)
{
    return *(__IO uint32_t *)(IAP_APP_BASE);
}

uint32_t iap_app_entry(void)
{
    return *(__IO uint32_t *)(IAP_APP_BASE + 4U);
}

iap_app_status_t iap_app_check(void)
{
    uint32_t sp    = iap_app_stack();
    uint32_t entry = iap_app_entry();

    /* 未烧录时主 FLASH 为 0xFF（注意：主 FLASH 擦除值 0xFF，EEPROM 才是随机值） */
    if ((sp == 0xFFFFFFFFU) || (entry == 0xFFFFFFFFU))
    {
        return IAP_APP_ERR_BLANK;
    }
    /* 初始 MSP：4 字节对齐，且必须落在 2KB SRAM 内部 */
    if (((sp & 0x03U) != 0U) || (sp <= IAP_RAM_BASE) || (sp > IAP_RAM_END))
    {
        return IAP_APP_ERR_STACK;
    }
    /* Reset_Handler：Thumb 地址 bit0=1，且必须落在 APP 区 */
    if (((entry & 0x01U) == 0U) || (entry < IAP_APP_BASE) || (entry >= IAP_APP_END))
    {
        return IAP_APP_ERR_ENTRY;
    }
    return IAP_APP_OK;
}

/* 跳转前外设复位：关 SysTick、清 NVIC、复位 BOOT 用过的外设/时钟树。
 * 说明：Cortex-M0 只有 32 根中断线，ICER[0]/ICPR[0] 即可覆盖；APP 的
 *       SystemInit() 会重新配置时钟（32MHz），这里复位 RCC 不影响 APP 启动。 */
static void iap_peripherals_deinit(void)
{
    /* 1. 关闭 SysTick（bsp_delay 启动的 1ms 节拍） */
    SysTick->CTRL = 0U;
    SysTick->LOAD = 0U;
    SysTick->VAL  = 0U;

    /* 2. 关闭并清除所有 NVIC 中断 */
    NVIC->ICER[0] = 0xFFFFFFFFU;
    NVIC->ICPR[0] = 0xFFFFFFFFU;

    /* 3. 复位 BOOT 使用过的外设：USART1（APP 重新初始化串口） */
    RCC_APB2PeriphResetCmd(RCC_APB2Periph_USART1, ENABLE);
    RCC_APB2PeriphResetCmd(RCC_APB2Periph_USART1, DISABLE);

    /* 4. 复位时钟配置（HSI 保持开启；APP 的 SystemInit 重新切到 32MHz） */
    RCC_DeInit();
}

void iap_jump_to_app(void)
{
    iap_app_status_t status = iap_app_check();
    uint32_t sp;
    uint32_t entry;

    if (status != IAP_APP_OK)
    {
        iap_puts("BAD APP\r\n");
        return;
    }

    sp    = iap_app_stack();
    entry = iap_app_entry();

    iap_puts("JUMP APP\r\n");

    __disable_irq();
    iap_peripherals_deinit();

    /* Cortex-M0 无 VTOR：把中断向量表重映射到 APP 基址（0x08001000） */
    FLASH->INT_VEC_OFFSET = IAP_APP_VECTOR_OFFSET;

    __set_MSP(sp);        /* 切换到 APP 初始栈顶 */
    __set_PRIMASK(0U);    /* 开总中断（APP main() 开头会再显式开一次） */

    ((iap_entry_t)entry)();   /* 等价于复位的"从向量表取 PC 跳转" */
}

/*==============================================================================
 *                       内部 FLASH 编程（主 FLASH）
 *============================================================================*/
/* 擦除镜像所需页数（按 128B 页，仅擦除 len 覆盖到的页） */
static int iap_erase_app(uint32_t image_len)
{
    uint32_t pages = (image_len + IAP_FLASH_PAGE_SIZE - 1U) / IAP_FLASH_PAGE_SIZE;
    uint32_t i;
    FLASH_Status status = FLASH_COMPLETE;

    FLASH_ClearFlag(FLASH_FLAG_EOP | FLASH_FLAG_BSY | FLASH_FLAG_WRPERR);
    for (i = 0U; (i < pages) && (status == FLASH_COMPLETE); i++)
    {
        status = FLASH_ErasePage(IAP_APP_BASE + (i * IAP_FLASH_PAGE_SIZE));
    }
    return (status == FLASH_COMPLETE) ? 0 : -1;
}

/* 写数据：主 FLASH 只支持半字编程（手册要求），最后 1 字节补 0xFF 凑半字。
 * 调用约束：address 为偶地址（IAP_APP_BASE + 偶数 offset）。 */
static int iap_program_bytes(uint32_t address, const uint8_t *data, uint16_t len)
{
    uint16_t i;
    FLASH_Status status = FLASH_COMPLETE;

    for (i = 0U; (uint16_t)(i + 1U) < len; i = (uint16_t)(i + 2U))
    {
        uint16_t half = (uint16_t)((uint16_t)data[i] | ((uint16_t)data[i + 1U] << 8));
        status = FLASH_ProgramHalfWord(address + (uint32_t)i, half);
        if (status != FLASH_COMPLETE)
        {
            return -1;
        }
    }
    if ((len & 0x01U) != 0U)
    {
        uint16_t half = (uint16_t)((uint16_t)data[len - 1U] | 0xFF00U);
        status = FLASH_ProgramHalfWord(address + (uint32_t)(len - 1U), half);
        if (status != FLASH_COMPLETE)
        {
            return -1;
        }
    }
    return 0;
}

/*==============================================================================
 *                            CRC16（CCITT-FALSE）
 *============================================================================*/
static uint16_t iap_crc16_update(uint16_t crc, uint8_t byte)
{
    uint8_t bit;

    crc ^= (uint16_t)((uint16_t)byte << 8);
    for (bit = 0U; bit < 8U; bit++)
    {
        if ((crc & 0x8000U) != 0U)
        {
            crc = (uint16_t)((uint16_t)(crc << 1) ^ 0x1021U);
        }
        else
        {
            crc = (uint16_t)(crc << 1);
        }
    }
    return crc;
}

/* 直接读 FLASH 计算 CRC（不占 RAM，可用于 12KB 镜像校验） */
static uint16_t iap_crc16_flash(uint32_t address, uint32_t length)
{
    uint16_t crc = 0xFFFFU;
    uint32_t i;

    for (i = 0U; i < length; i++)
    {
        crc = iap_crc16_update(crc, *(__IO uint8_t *)(address + i));
    }
    return crc;
}

/*==============================================================================
 *                            串口帧收发辅助
 *============================================================================*/
static void iap_send(uint8_t byte)
{
    Usart_SendByte(DEBUG_USARTx, byte);
}

static void iap_ack(void)
{
    iap_send(IAP_ACK);
}

static void iap_nak(void)
{
    iap_send(IAP_NAK);
}

/* 读 1 字节，超时返回 -1 */
static int iap_rx_byte(uint32_t timeout_ms)
{
    uint32_t start = hal_get_tick();
    uint8_t  byte;

    for (;;)
    {
        if (Usart_RxRead(&byte, 1U) == 1U)
        {
            return (int)byte;
        }
        if ((hal_get_tick() - start) >= timeout_ms)
        {
            return -1;
        }
    }
}

/* 读 len 字节，任一字节超时返回 -1 */
static int iap_rx_bytes(uint8_t *buf, uint16_t len, uint32_t timeout_ms)
{
    uint16_t i;

    for (i = 0U; i < len; i++)
    {
        int byte = iap_rx_byte(timeout_ms);
        if (byte < 0)
        {
            return -1;
        }
        buf[i] = (uint8_t)byte;
    }
    return 0;
}

/*==============================================================================
 *                            升级命令处理
 *============================================================================*/
static void iap_handle_start(void)
{
    uint8_t hdr[6];
    uint32_t len;
    uint16_t crc;

    if (iap_rx_bytes(hdr, (uint16_t)sizeof(hdr), IAP_BYTE_TIMEOUT_MS) != 0)
    {
        iap_nak();
        return;
    }
    len = (uint32_t)hdr[0]
        | ((uint32_t)hdr[1] << 8)
        | ((uint32_t)hdr[2] << 16)
        | ((uint32_t)hdr[3] << 24);
    crc = (uint16_t)((uint16_t)hdr[4] | ((uint16_t)hdr[5] << 8));

    /* 镜像至少要含向量表前 2 个字（初始 MSP + Reset_Handler） */
    if ((len < 8U) || (len > IAP_APP_SIZE))
    {
        iap_puts("BAD LEN\r\n");
        iap_nak();
        return;
    }

    FLASH_Unlock();
    if (iap_erase_app(len) != 0)
    {
        FLASH_Lock();
        iap_nak();
        return;
    }

    s_image_len = len;
    s_image_off = 0U;
    s_image_crc = crc;
    iap_ack();
}

static void iap_handle_data(void)
{
    uint8_t hdr[3];
    uint16_t offset;
    uint16_t n;

    if (iap_rx_bytes(hdr, (uint16_t)sizeof(hdr), IAP_BYTE_TIMEOUT_MS) != 0)
    {
        iap_nak();
        return;
    }
    offset = (uint16_t)((uint16_t)hdr[0] | ((uint16_t)hdr[1] << 8));
    n      = (uint16_t)hdr[2];

    if ((n == 0U) || (n > IAP_DATA_MAX) || ((offset & 0x01U) != 0U))
    {
        iap_nak();
        return;
    }
    if (iap_rx_bytes(s_data_buf, n, IAP_BYTE_TIMEOUT_MS) != 0)
    {
        iap_nak();
        return;
    }
    /* 只接受顺序写入，防止主机/线路错位写坏镜像 */
    if (((uint32_t)offset != s_image_off) || (((uint32_t)offset + n) > s_image_len))
    {
        iap_nak();
        return;
    }
    if (iap_program_bytes(IAP_APP_BASE + (uint32_t)offset, s_data_buf, n) != 0)
    {
        iap_nak();
        return;
    }

    s_image_off += n;
    iap_ack();
}

static void iap_handle_end(void)
{
    uint8_t buf[2];
    uint16_t crc;
    iap_app_status_t app_status;

    if (iap_rx_bytes(buf, (uint16_t)sizeof(buf), IAP_BYTE_TIMEOUT_MS) != 0)
    {
        iap_nak();
        return;
    }
    crc = (uint16_t)((uint16_t)buf[0] | ((uint16_t)buf[1] << 8));

    if ((s_image_off != s_image_len) || (crc != s_image_crc))
    {
        iap_nak();
        return;
    }
    /* 读回 FLASH 再算一遍 CRC，确保写入内容正确 */
    if (iap_crc16_flash(IAP_APP_BASE, s_image_len) != s_image_crc)
    {
        iap_nak();
        return;
    }
    app_status = iap_app_check();
    if (app_status != IAP_APP_OK)
    {
        iap_nak();
        return;
    }

    FLASH_Lock();
    iap_ack();

    /* 升级成功：清除 EEPROM 升级标志，避免下次上电再次进入升级模式 */
    (void)iap_upgrade_flag_clear();

    iap_puts("CRC OK\r\n");
    delay_ms(20U);      /* 等最后一字节从移位寄存器发完 */
    iap_jump_to_app();  /* 校验通过，不返回 */
}

/* 升级模式主循环：逐帧处理命令；END 成功后跳转 APP（不返回） */
void iap_upgrade_mode(void)
{
    iap_puts("IAP MODE\r\n");

    for (;;)
    {
        int cmd = iap_rx_byte(IAP_BYTE_TIMEOUT_MS);

        if (cmd < 0)
        {
            continue;   /* 空闲等待，可继续接帧 */
        }
        switch ((uint8_t)cmd)
        {
            case IAP_CMD_START:
                iap_handle_start();
                break;
            case IAP_CMD_DATA:
                iap_handle_data();
                break;
            case IAP_CMD_END:
                iap_handle_end();
                break;
            case IAP_CMD_ABORT:
                FLASH_Lock();
                s_image_len = 0U;
                s_image_off = 0U;
                s_image_crc = 0U;
                iap_ack();
                break;
            default:
                iap_nak();
                break;
        }
    }
}

/*==============================================================================
 *                       上电升级窗口（等待 'U'/'u'）
 *============================================================================*/
int iap_wait_upgrade_cmd(uint32_t timeout_ms)
{
    uint32_t start = hal_get_tick();
    uint8_t  byte;

    for (;;)
    {
        while (Usart_RxRead(&byte, 1U) == 1U)
        {
            if ((byte == IAP_UPGRADE_CMD) || (byte == IAP_UPGRADE_CMD_LOWER))
            {
                return 1;
            }
            /* 窗口内的其它字节直接丢弃 */
        }
        if ((hal_get_tick() - start) >= timeout_ms)
        {
            return 0;
        }
    }
}
