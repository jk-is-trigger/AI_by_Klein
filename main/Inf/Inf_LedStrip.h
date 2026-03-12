#ifndef __INF_LEDSTRIP_H__
#define __INF_LEDSTRIP_H__

#include "Common_Config.h"

/**
 * @brief 灯带的初始化
 *
 */
void Inf_LedStrip_Init(void);

/**
 * @brief 点亮某一个灯，下标从0开始
 *
 * @param index
 * @param red
 * @param green
 * @param blue
 */
void Inf_LedStrip_OnLight(uint32_t index, uint32_t red, uint32_t green, uint32_t blue);

/**
 * @brief 刷新灯带，这个函数在设置点亮灯之后使用，也就是Inf_LedStrip_OnLight之后使用，只有使用修改的灯才会生效
 * 
 */
void Inf_LedStrip_Refresh(void);

/**
 * @brief 关闭灯带所有的灯光
 * 
 */
void Inf_LedStrip_OffAllLight(void);

#endif /* __INF_LEDSTRIP_H__ */