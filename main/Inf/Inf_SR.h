#ifndef __INF_SR_H__
#define __INF_SR_H__

#include "stddef.h"

#include "esp_afe_sr_models.h"
#include "model_path.h"
#include "esp_mn_iface.h"
#include "esp_mn_models.h"

/**
 * @brief 语音模块的初始化
 *
 */
void Inf_SR_Init(void);

/**
 * @brief 获取喂送给sr模型的数据个数
 *
 * @return int 返回需要喂送数据的个数，喂送的每一个元素是uint16
 */
int Inf_SR_GetFeedChunkSize(void);

/**
 * @brief 获取在喂送sr模型数据时的通道数量
 *
 * @return int 喂送数据的通道数
 */
int Inf_SR_GetFeedChannelNum(void);

/**
 * @brief 相sr语音识别模型喂送数据
 *
 */
void Inf_SR_FeedDatas(int16_t *audio_datas);

/**
 * @brief 从sr模型获取经过模型跑过的数据
 *
 * @param read_sr_datas 获取到从模型跑过的数据
 */
void Inf_SR_FetchDatas(afe_fetch_result_t **read_sr_datas);

/**
 * @brief 清空sr模型缓冲区的数据
 *
 */
void Inf_SR_ClearBuffer(void);

#endif /* __INF_SR_H__ */