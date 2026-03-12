#ifndef __INF_ENCODER_H__
#define __INF_ENCODER_H__

#include "stddef.h"
#include "stdint.h"
#include "Common_Config.h"

/**
 * @brief 初始化音频编码器
 *
 */
void Inf_Encoder_Init(void);

/**
 * @brief 获取编码一帧数据所需的字节大小
 *
 * @param pcm_size 需要获取多少个pcm数据
 * @param opus_size 编码之后的opus数据的大小
 */
void Inf_Encoder_GetFrameSize(int *pcm_size, int *opus_size);

/**
 * @brief 将PCM音频数据编码成OPUS数据
 *
 * @param in_frame_buffer 输入的PCM数据存放位置
 * @param out_frame_buffer 编码之后的OPUS数据存放位置
 * @param pcm_size 所需要的输入PCM数据长度空间，这个长度获取需调用esp_xxx_enc_get_frame_size
 * @param opus_size 所需要的输出数据长度空间，这个长度获取需调用esp_xxx_enc_get_frame_size
 * @param encoded_bytes 实际编码之后的数据长度
 */
Com_Status Inf_Encoder_Encoding(uint8_t *in_frame_buffer, uint8_t *out_frame_buffer, int pcm_size, int opus_size, int *encoded_bytes);

#endif /* __INF_ENCODER_H__ */