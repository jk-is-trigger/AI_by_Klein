#ifndef __INF_KEY_H__
#define __INF_KEY_H__

#include "stddef.h"
#include "Common_Config.h"

#include <stdio.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/timers.h"
#include "freertos/semphr.h"
#include "freertos/event_groups.h"
#include "esp_idf_version.h"
#include "unity.h"
#include "iot_button.h"
#include "button_adc.h"

/**
 * @brief 按键的初始化
 *
 */
void Inf_KEY_Init(void);

/**
 * @brief 注册按键事件的回调（注册按键事件的处理函数）
 *
 * @param key 往哪一个按键进行注册
 * @param event 该按键是什么事件触发
 * @param cb 事件处理函数
 */
void Inf_KEY_RegisterEventCallback(Key_Num key, button_event_t event, button_cb_t cb);

#endif /* __INF_KEY_H__ */