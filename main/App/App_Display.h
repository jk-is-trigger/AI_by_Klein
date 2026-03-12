#ifndef __APP_DISPLAY_H__
#define __APP_DISPLAY_H__

#include "Common_Config.h"

/**
 * @brief 初始化显示屏幕模块
 *
 */
void App_Display_Init(void);

/**
 * @brief 设置标题显示内容
 *
 * @param datas
 */
void App_Display_SetTitleText(char *datas);

/**
 * @brief 设置内容标签显示文字
 *
 * @param datas
 */
void App_Display_SetContentText(char *datas);

/**
 * @brief 设置emoji显示文字
 *
 * @param datas
 */
void App_Display_SetEmojiText(char *emotion);

/**
 * @brief 显示二维码
 *
 * @param datas
 * @param len
 */
void App_Display_ShowQRCode(void *datas, size_t len);

/**
 * @brief 删除二维码
 *
 */
void App_Display_DeleteQRCode(void);

/**
 * @brief 改变屏幕背光的亮度
 *
 * @param brightness 输入亮度程度，亮度的数值0-100
 */
void App_Display_ChangeScreenBrightness(uint8_t brightness);

#endif /* __APP_DISPLAY_H__ */