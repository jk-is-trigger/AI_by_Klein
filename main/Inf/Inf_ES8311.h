#ifndef __INF_ES8311_H__
#define __INF_ES8311_H__

#include "stdint.h"
#include "Common_Config.h"


/**
 * @brief 初始化ES8311
 *
 */
void Inf_ES8311_Init(void);

/**
 * @brief 开启编码器
 *
 */
void Inf_ES8311_Open(void);

/**
 * @brief 关闭编码器
 *
 */
void Inf_ES8311_Close(void);

/**
 * @brief 设置音量的大小
 *
 * @param volume 音量的大小值，数字范围在0-100
 */
void Inf_ES8311_SetVolume(int volume);

/**
 * @brief 设置扬声器是否开启静音，true是开启静音，false是关闭静音
 *
 * @param is_open
 */
void Inf_ES8311_SetSilentMode(bool is_open);

/**
 * @brief 读取ES8311的数据
 *
 * @param datas 把读取到的数据存放在哪里
 * @param len 想要读取多少个字节的数据
 * @param physical_len 返回实际读取的字节个数
 * @return Com_Status 返回读取的状态
 */
Com_Status Inf_ES8311_ReadDatas(uint8_t *datas, int len);

/**
 * @brief 向ES8311中写入数据
 *
 * @param datas 要写入的数据
 * @param len 写入的数据的字节个数
 * @return Com_Status 返回写入数据的状态
 */
Com_Status Inf_ES8311_WriteDatas(uint8_t *datas, int len);

#endif /* __INF_ES8311_H__ */