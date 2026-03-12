#ifndef __INF_IOT_H__
#define __INF_IOT_H__

#include "Common_Config.h"

/**
 * @brief 系统外设的描述体
 *
 * @return char*
 */
char *Inf_IOT_GetDescriptors(void);

/**
 * @brief 系统外设的当前状态
 *
 * @return char*
 */
char *Inf_IOT_GetStatus(void);

#endif /* __INF_IOT_H__ */