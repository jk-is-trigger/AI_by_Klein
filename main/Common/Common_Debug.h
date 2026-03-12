#ifndef __COMMON_DEBUG_H__
#define __COMMON_DEBUG_H__

#include "esp_log.h"
#include "string.h"
#include "stdio.h"

extern char TAG[128];

#define DEBUG 1

#if (DEBUG == 1)

#define MY_LOGE(format, ...)                                \
    do                                                      \
    {                                                       \
        sprintf(TAG, "[%20s:%4d]", __FILENAME__, __LINE__); \
        ESP_LOGE(TAG, format, ##__VA_ARGS__);               \
    } while (0)
#define MY_LOGW(format, ...)                                \
    do                                                      \
    {                                                       \
        sprintf(TAG, "[%20s:%4d]", __FILENAME__, __LINE__); \
        ESP_LOGW(TAG, format, ##__VA_ARGS__);               \
    } while (0)

#define MY_LOGI(format, ...)                                \
    do                                                      \
    {                                                       \
        sprintf(TAG, "[%20s:%4d]", __FILENAME__, __LINE__); \
        ESP_LOGI(TAG, format, ##__VA_ARGS__);               \
    } while (0)

#define MY_LOGD(format, ...)                                                       \
    do                                                                             \
    {                                                                              \
        printf("[%20s:%4d]: " format "\n", __FILENAME__, __LINE__, ##__VA_ARGS__); \
    } while (0)

#define MY_LOGV(format, ...)                                \
    do                                                      \
    {                                                       \
        sprintf(TAG, "[%20s:%4d]", __FILENAME__, __LINE__); \
        ESP_LOGV(TAG, format, ##__VA_ARGS__);               \
    } while (0)
#else
#define MY_LOGE(format, ...)
#define MY_LOGW(format, ...)
#define MY_LOGI(format, ...)
#define MY_LOGD(format, ...)
#define MY_LOGV(format, ...)
#endif

#endif /* __COMMON_DEBUG_H__ */