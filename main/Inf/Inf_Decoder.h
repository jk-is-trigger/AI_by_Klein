#ifndef __INF_DECODER_H__
#define __INF_DECODER_H__

#include "stddef.h"
#include "Common_Config.h"

/**
 * @brief 解码器初始化
 *
 */
void Inf_Decoder_Init(void);

/**
 * @brief 解码输入的数据，将输入的数据解码为pcm
 *
 * @param in_data data 输入的数据（opus）
 * @param in_data_size 输入的数据大小
 * @param out_data 输出的数据，这里只需要提供指针就可以，内存空间由该函数创建，但是需注意，使用完该函数需进行释放所申请的内存
 * @param out_data_size 输出的数据字节个数
 * @return Com_Status 返回解码的状态
 */
Com_Status Inf_Decoder_DecoderFrame(uint8_t *in_data, int in_data_size, uint8_t **out_data, int *out_data_size);

/**
 * @brief 释放解码输出的内存
 *
 */
void Inf_Decoder_FreeDecoderOutMemory(void);

#endif /* __INF_DECODER_H__ */