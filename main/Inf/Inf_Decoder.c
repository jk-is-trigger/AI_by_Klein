#include "Inf_Decoder.h"
#include "Common_Debug.h"

#include "esp_opus_dec.h"

typedef struct
{
    bool use_common_api;
    esp_audio_dec_handle_t decoder;
    esp_audio_dec_out_frame_t out_frame;
    bool decode_err;
} write_ctx_t;

static write_ctx_t write_ctx;

// 解码输出的数据对象
static esp_audio_dec_out_frame_t *out_frame;

/**
 * @brief 解码器初始化
 *
 */
void Inf_Decoder_Init(void)
{

    // 1、配置opus编码器
    esp_opus_dec_cfg_t opus_cfg = {
        .sample_rate = 16000,                                // 编码率为16K
        .channel = 1,                                        // 通道为1个通道
        .frame_duration = ESP_OPUS_DEC_FRAME_DURATION_60_MS, // 设置音频的一帧为60ms
        .self_delimited = false                              // 固定帧长时通常不需要自定界
    };
    memset(&write_ctx, 0, sizeof(write_ctx));

    // 2、打开解码器
    esp_opus_dec_open(&opus_cfg, sizeof(opus_cfg), &write_ctx.decoder);
}

/**
 * @brief 解码输入的数据，将输入的数据解码为pcm
 *
 * @param in_data data 输入的数据（opus）
 * @param in_data_size 输入的数据大小
 * @param out_data 输出的数据，这里只需要提供指针就可以，内存空间由该函数创建，但是需注意，使用完该函数需进行释放所申请的内存
 * @param out_data_size 输出的数据字节个数
 * @return Com_Status 返回解码的状态
 */
Com_Status Inf_Decoder_DecoderFrame(uint8_t *in_data, int in_data_size, uint8_t **out_data, int *out_data_size)
{
    if (write_ctx.decode_err)
    {
        MY_LOGE("解码器出现错误");
        return Com_ERROR;
    }
    // 1、传入输入的数据
    esp_audio_dec_in_raw_t raw = {
        .buffer = in_data,
        .len = in_data_size,
    };
    // 2、拿到输出的帧对象
    out_frame = &write_ctx.out_frame;
    int ret = 0;

    // 3、为解码输出帧提供内存空间
    out_frame->buffer = (uint8_t *)heap_caps_malloc((20) * 1024, MALLOC_CAP_SPIRAM);
    if (out_frame->buffer == NULL)
    {
        MY_LOGE("存放解码后的数据内存申请错误,可能内存不足");
        out_frame->len = 0;
        return Com_ERROR;
    }

    // 4、输入的数据可能不止一帧音频数据，由于每一次调用进程解码只能解1帧，所以需多次调用
    while (raw.len)
    {
        esp_audio_dec_info_t aud_info;
        ret = esp_opus_dec_decode(write_ctx.decoder, &raw, out_frame, &aud_info);
        if (ret == ESP_AUDIO_ERR_BUFF_NOT_ENOUGH)
        {
            // When output buffer for pcm is not enough, need reallocate it according reported `needed_size` and retry
            uint8_t *new_buf = heap_caps_realloc(out_frame->buffer, out_frame->needed_size, MALLOC_CAP_SPIRAM);
            if (new_buf == NULL)
            {
                MY_LOGE("解码失败，内存不足");
                free(out_frame->buffer);
                out_frame->buffer = NULL;
                out_frame->len = 0;
                return Com_ERROR;
            }
            out_frame->buffer = new_buf;
            out_frame->len = out_frame->needed_size;
            continue;
        }
        if (ret != ESP_AUDIO_ERR_OK)
        {
            MY_LOGE("解码数据失败， ret %d", ret);
            // write_ctx.decode_err = true;
            esp_opus_dec_reset(&write_ctx.decoder); // 如果解码失败，重置解码器状态
            free(out_frame->buffer);
            out_frame->buffer = NULL;
            out_frame->len = 0;
            return Com_ERROR;
        }
        raw.len -= raw.consumed;
        raw.buffer += raw.consumed;
    }
    *out_data = out_frame->buffer;
    *out_data_size = out_frame->len;
    return Com_OK;
}

/**
 * @brief 释放解码输出的内存
 *
 */
void Inf_Decoder_FreeDecoderOutMemory(void)
{
    if (out_frame->buffer)
    {
        free(out_frame->buffer);
        out_frame->buffer = NULL;
        out_frame->len = 0;
    }
}