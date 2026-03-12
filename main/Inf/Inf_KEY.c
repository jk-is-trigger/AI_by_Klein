#include "Inf_KEY.h"
#include "Common_Debug.h"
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

// 按键1的句柄
static button_handle_t key1Handle;
// 按键2的句柄
static button_handle_t key2Handle;

/**
 * @brief 按键的初始化
 *
 */
void Inf_KEY_Init(void)
{
    esp_err_t ret;

    // 1、配置按键所需的ADC配置
    button_config_t btn_cfg = {
        .long_press_time = 1500,
    }; // 配置长按和短按的时间
    button_adc_config_t btn_adc_cfg = {
        .unit_id = ADC_UNIT_1,
        .adc_channel = 7,
    };

    // 2.1、配置第一个按键的电压参数以及安装该按键驱动
    btn_adc_cfg.button_index = 1;
    btn_adc_cfg.min = 0;
    btn_adc_cfg.max = 500;
    ret = iot_button_new_adc_device(&btn_cfg, &btn_adc_cfg, &key1Handle);
    if (ret != ESP_OK)
    {
        MY_LOGE("按键1创建失败");
    }

    // 2.2、配置第二个按键的电压参数以及安装该按键驱动
    btn_adc_cfg.button_index = 2;
    btn_adc_cfg.min = 3300 / 2 - 500;
    btn_adc_cfg.max = 3300 / 2 + 500;
    ret = iot_button_new_adc_device(&btn_cfg, &btn_adc_cfg, &key2Handle);
    if (ret != ESP_OK)
    {
        MY_LOGE("按键2创建失败");
    }
}

/**
 * @brief 注册按键事件的回调（注册按键事件的处理函数）
 *
 * @param key 往哪一个按键进行注册
 * @param event 该按键是什么事件触发
 * @param cb 事件处理函数
 */
void Inf_KEY_RegisterEventCallback(Key_Num key, button_event_t event, button_cb_t cb)
{
    // 判断是哪一个按键进行注册事件回调
    if (key == KEY1)
    {
        iot_button_register_cb(key1Handle, event, NULL, cb, (void *)key);
    }
    else if (key == KEY2)
    {
        iot_button_register_cb(key2Handle, event, NULL, cb, (void *)key);
    }
}