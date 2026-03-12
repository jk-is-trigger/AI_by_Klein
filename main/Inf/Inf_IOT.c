#include "Inf_IOT.h"

char *descriptors =
#include "descriptors.txt"
    ;

char *iot_status =
#include "iot_status.txt"
    ;

/**
 * @brief 系统外设的描述体
 *
 * @return char*
 */
char *Inf_IOT_GetDescriptors(void)
{
    return descriptors;
}

/**
 * @brief 系统外设的当前状态
 *
 * @return char*
 */
char *Inf_IOT_GetStatus(void)
{

    return iot_status;
}
