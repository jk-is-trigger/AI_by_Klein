#include "Inf_SR.h"

/****************** 语音识别模块 ******************/

// 语音识别的句柄
static esp_afe_sr_iface_t *afe_handle;
// 语音识别的实例化对象
static esp_afe_sr_data_t *afe_data;

/**
 * @brief 语音模块的初始化
 *
 */
void Inf_SR_Init(void)
{
    // 1、初始化sr模型，生成的模型代码存储在名字为model的分区中
    srmodel_list_t *models = esp_srmodel_init("model");
    // 2、配置模型的一些参数
    afe_config_t *afe_config = afe_config_init("M", models, AFE_TYPE_VC, AFE_MODE_HIGH_PERF);
    afe_config->aec_init = false;                                /*禁用回声消除*/
    afe_config->se_init = false;                                 /*禁用语音增强*/
    afe_config->ns_init = true;                                  /* 必须启用噪声抑制 */
    afe_config->afe_ns_mode = AFE_NS_MODE_WEBRTC;                /* 建议使用SSP模式,降噪效果更强*/
    afe_config->vad_init = true;                                 /*启用语音端点检测*/
    afe_config->vad_mode = VAD_MODE_3;                           /*数值越大,人声认定越严格*/
    afe_config->vad_min_speech_ms = 300;                         /*人声认定的最短时间*/
    afe_config->vad_min_noise_ms = 500;                          /*静音认定的最短时间*/
    afe_config->wakenet_init = true;                             /*启动唤醒词*/
    afe_config->wakenet_mode = DET_MODE_95;                      /*值越大,越不容易误触发*/
    afe_config->agc_init = false;                                /*关闭自动增益*/
    afe_config->memory_alloc_mode = AFE_MEMORY_ALLOC_MORE_PSRAM; /*使用外部SRAM*/

    // 3、获取句柄
    afe_handle = (esp_afe_sr_iface_t *)esp_afe_handle_from_config(afe_config);
    // 4、创建实例
    afe_data = afe_handle->create_from_config(afe_config);
}

/**
 * @brief 获取喂送给sr模型的数据个数
 *
 * @return int 返回需要喂送数据的个数，喂送的每一个元素是uint16
 */
int Inf_SR_GetFeedChunkSize(void)
{
    return (afe_handle->get_feed_chunksize(afe_data));
}

/**
 * @brief 获取在喂送sr模型数据时的通道数量
 *
 * @return int 喂送数据的通道数
 */
int Inf_SR_GetFeedChannelNum(void)
{
    return (afe_handle->get_feed_channel_num(afe_data));
}

/**
 * @brief 向sr语音识别模型喂送数据
 *
 */
void Inf_SR_FeedDatas(int16_t *audio_datas)
{
    (afe_handle->feed(afe_data, audio_datas));
}

/**
 * @brief 从sr模型获取经过模型跑过的数据
 *
 * @param read_sr_datas 获取到从模型跑过的数据
 */
void Inf_SR_FetchDatas(afe_fetch_result_t **read_sr_datas)
{
    *read_sr_datas = (afe_handle->fetch(afe_data));
}

/**
 * @brief 清空sr模型缓冲区的数据
 *
 */
void Inf_SR_ClearBuffer(void)
{
    // 清除缓冲区数据
    afe_handle->reset_buffer(afe_data);
}
