/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @brief   例程 42：I2C1 从机（寄存器读写，中断收发）
  * @note    移植自原厂工程 20_I2Cslave（HK32F030M_Project/src/main.c）
  *          - 从机地址：7 位 0x58（I2C_OwnAddress1 = 0xB0，主机写 0xB0 / 读 0xB1）
  *          - 引脚：PC5 = I2C1_SDA（AF0），PC6 = I2C1_SCL（AF0），开漏 + 上拉
  *          - 主机写事务：首字节为寄存器地址（0x00 为测试寄存器），其后字节写入
  *            I2C_REG_RECEIVE_TEST[10]；
  *          - 主机读事务：从 I2C_REG_SEND_TEST[10]（初值 0x20~0x29）顺序输出；
  *          - 收发长度由 I2C1_IRQHandler（hk32f030m_it.c）在 STOPF 时更新，
  *            主循环检测到计数非 0 后经 USART1/RTT 打印并清零。
  ******************************************************************************
  */

#include "main.h"
#include "iic.h"
#include "bsp_usart.h"
#include "bsp_delay.h"

#define I2C_REG_TEST_SIZE   10

/* 以下变量定义在 hk32f030m_it.c（I2C1_IRQHandler 维护） */
extern uint8_t I2C_REG_SEND_TEST[I2C_REG_TEST_SIZE];
extern uint8_t I2C_REG_RECEIVE_TEST[I2C_REG_TEST_SIZE];
extern uint8_t receive_data_lens;
extern uint8_t send_data_lens;

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  uint8_t i = 0;

  /* 配置调试串口：USART1 115200 8-N-1（原厂 HKUsart_Init()）
     串口未初始化时 printf 仍可通过 SEGGER RTT 输出 */
  USART_Config();

  /* 配置 SysTick 1ms 时基（原厂用 delay() 软件循环，本移植改用 bsp_delay） */
  delay_init();

  /* I2C1 从机初始化 */
  HKIIC_Init();

  printf("\r\n ---I2C从机寄存器读写实验（7位地址0x%x）--- \r\n", (unsigned int)(I2C_SLAVE_ADDR >> 1));

  while (1)
  {
    /* 主机读事务结束：打印从机发送的数据 */
    if (send_data_lens > 0)
    {
      printf("\r\nsend:");
      for (i = 0; i < send_data_lens; i++)
      {
        printf("\t0x%x ", I2C_REG_SEND_TEST[i]);
      }
      send_data_lens = 0;
    }

    /* 主机写事务结束：打印从机接收到的数据 */
    if (receive_data_lens > 0)
    {
      printf("\r\nreceive:");
      for (i = 0; i < receive_data_lens; i++)
      {
        printf("\t0x%x ", I2C_REG_RECEIVE_TEST[i]);
      }
      receive_data_lens = 0;
    }

    /* 降低空循环频率；I2C 从机收发全部在 I2C1_IRQHandler 中完成 */
    delay_ms(10);
  }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(char* file, uint32_t line)
{
  /* User can add his own implementation to report the file name and line number,
     tex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
}
#endif /* USE_FULL_ASSERT */
