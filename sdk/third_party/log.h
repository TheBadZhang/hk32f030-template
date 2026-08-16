#ifndef _LOG_H_
#define _LOG_H_

#ifdef __cplusplus
extern "C" {
#endif

#ifdef LOG_LEVEL_NONE
#undef LOG_LEVEL_NONE
#endif

#ifdef LOG_LEVEL_ERROR
#undef LOG_LEVEL_ERROR
#endif

#ifdef LOG_LEVEL_WARN
#undef LOG_LEVEL_WARN
#endif

#ifdef LOG_LEVEL_INFO
#undef LOG_LEVEL_INFO
#endif

#ifdef LOG_LEVEL_DEBUG
#undef LOG_LEVEL_DEBUG
#endif

#define LOG_LEVEL_NONE  0
#define LOG_LEVEL_ERROR 1
#define LOG_LEVEL_WARN  2
#define LOG_LEVEL_INFO  3
#define LOG_LEVEL_DEBUG 4

#ifndef LOG_LEVEL
#define LOG_LEVEL LOG_LEVEL_DEBUG
#endif


#include "printf.h"

#define log_error(msg...) printf("\n  [ERR]: " msg)
#define log_warn(msg...)  printf("\n [WARN]: " msg)
#define log_info(msg...)  printf("\n [INFO]: " msg)
#define log_debug(msg...) printf("\n[DEBUG]: " msg)


#ifdef __cplusplus
}
#endif

#endif // _LOG_H_
