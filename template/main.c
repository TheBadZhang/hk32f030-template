/**
  ******************************************************************************
  * @file    main.c
  * @author  HK32F030M_SDK
  * @version V1.0
  * @brief   应用模板主函数
  * @note    进入 main 时系统时钟已由 SystemInit 配置为 HSI 32MHz
  ******************************************************************************
  */

#include "main.h"

/**
  * @brief  主函数
  * @param  无
  * @retval 无
  */
int main(void)
{
  /* 系统时钟已配置为 32MHz（SystemInit 完成） */

  /* 在此添加用户初始化代码 */

  /* 无限循环 */
  while (1)
  {
  }
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  报告 assert_param 错误发生的文件和行号
  * @param  file：源文件名
  * @param  line：出错行号
  * @retval 无
  */
void assert_failed(char* file, uint32_t line)
{
  /* 用户可添加自己的实现，例如：
     printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  while (1)
  {
  }
}
#endif /* USE_FULL_ASSERT */
