/*********************************************************************
*                   (c) SEGGER Microcontroller GmbH                  *
*                        The Embedded Experts                        *
*                           www.segger.com                           *
**********************************************************************
*                                                                    *
*        SEGGER RTT * Real Time Transfer for embedded targets        *
*                  https://github.com/SEGGERMicro/RTT                *
*                                                                    *
**********************************************************************

---------------------------END-OF-HEADER------------------------------
Purpose : User configuration file for RTT.
          For available configuration,
          refer to SEGGER_RTT_ConfDefaults.h.

          HK32F030M_SDK 定制：SRAM 仅 2~4KB，
          上行缓冲 1024B 缩至 256B，只保留通道 0，节省 RAM。
----------------------------------------------------------------------
*/

#ifndef SEGGER_RTT_CONF_H
#define SEGGER_RTT_CONF_H


/*********************************************************************
*
*       Defines, configurable
*
**********************************************************************
*/

// 最多 1 个上行缓冲区（通道 0），省 RAM
#define SEGGER_RTT_MAX_NUM_UP_BUFFERS             (1)

// 最多 1 个下行缓冲区（通道 0），省 RAM
#define SEGGER_RTT_MAX_NUM_DOWN_BUFFERS           (1)

// 上行缓冲区大小（Target -> Host），默认 1024，此处缩至 256
#define BUFFER_SIZE_UP                            (256)

// 下行缓冲区大小（Host -> Target），保持默认 16
#define BUFFER_SIZE_DOWN                          (16)

#endif
/*************************** End of file ****************************/
