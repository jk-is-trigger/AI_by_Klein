#include "Inf_Encoder.h"

#include "esp_opus_enc.h"
#include "esp_audio_enc.h"

// 音频编码器句柄
static esp_audio_enc_handle_t encoder = NULL;
// 编码器的输入配置
static esp_audio_enc_in_frame_t in_frame;
// 编码器的输出配置
static esp_audio_enc_out_frame_t out_frame;

/**
 * @brief 初始化音频编码器
 *
 */
void Inf_Encoder_Init(void)
{
    // 1、配置音频编码器(opus)的参数
    esp_opus_enc_config_t opus_cfg = {
        .sample_rate = 16000,  // 音频的采样率
        .channel = 1,          // 音频的通道个数
        .bits_per_sample = 16, // 音频的采样位深
        .bitrate = 9000,
        .frame_duration = ESP_OPUS_ENC_FRAME_DURATION_60_MS, // 一帧声音的采样持续时间
        .application_mode = ESP_OPUS_ENC_APPLICATION_VOIP,
        .complexity = 4  , // 配置压缩等级（复杂度越高音质越好，但是越耗时间）
    };
    // 2、打开音频编码器
    esp_opus_enc_open(&opus_cfg, sizeof(esp_opus_enc_config_t), &encoder);
}

/**
 * @brief 获取编码一帧数据所需的字节大小
 *
 * @param pcm_size 需要获取多少个pcm数据
 * @param opus_size 编码之后的opus数据的大小
 */
void Inf_Encoder_GetFrameSize(int *pcm_size, int *opus_size)
{
    esp_opus_enc_get_frame_size(encoder, pcm_size, opus_size);
}

/**
 * @brief 将PCM音频数据编码成OPUS数据
 *
 * @param in_frame_buffer 输入的PCM数据存放位置
 * @param out_frame_buffer 编码之后的OPUS数据存放位置
 * @param pcm_size 所需要的输入PCM数据长度空间，这个长度获取需调用esp_xxx_enc_get_frame_size
 * @param opus_size 所需要的输出数据长度空间，这个长度获取需调用esp_xxx_enc_get_frame_size
 * @param encoded_bytes 实际编码之后的数据长度
 */
Com_Status Inf_Encoder_Encoding(uint8_t *in_frame_buffer, uint8_t *out_frame_buffer, int pcm_size, int opus_size, int *encoded_bytes)
{
    // 1、配置编码器的输入和输出设置
    in_frame.buffer = in_frame_buffer;
    in_frame.len = (uint32_t)pcm_size;
    out_frame.buffer = out_frame_buffer;
    out_frame.len = (uint32_t)opus_size;
    // 2、执行编码
    esp_audio_err_t err = esp_opus_enc_process(encoder, &in_frame, &out_frame);
    if (err == ESP_AUDIO_ERR_OK)
    {
        // 成功编码
        *encoded_bytes = out_frame.encoded_bytes;
        return Com_OK;
    }
    else
    {
        // 编码失败
        *encoded_bytes = 0;
        return Com_ERROR;
    }
    return Com_ERROR;
}
