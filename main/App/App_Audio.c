#include "App_Audio.h"
#include "Inf_ES8311.h"
#include "Inf_SR.h"
#include "Inf_Encoder.h"
#include "Inf_Decoder.h"
#include "Common_Config.h"
#include "Common_Debug.h"
#include "App_CommunicationXIAOZHI.h"
#include "Dri_Websocket.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"
#include "freertos/semphr.h"

// 将ES8311数据存放至esp_to_sr_buffer缓冲区的任务相关宏定义
#define ES8311AUDIO_TO_SRBUFFER_TASK_NAME "es8311tosr"
#define ES8311AUDIO_TO_SRBUFFER_TASK_STACKDEPTH (7) * 1024
#define ES8311AUDIO_TO_SRBUFFER_TASK_PRIORITY 4
TaskHandle_t es8311Audio_to_sr_handle;
// 将ES8311数据存放至esp_to_sr_buffer缓冲区的任务执行函数
void App_Audio_Es8311AudioToSRBufferTaskFunc(void *args);

// 将esp_to_sr_buffer缓冲区的数据喂给sr模型的任务相关宏定义
#define SRBUFFER_TO_SRMODEL_TASK_NAME "srbuf2srmodel"
#define SRBUFFER_TO_SRMODEL_TASK_STACKDEPTH (7) * 1024
#define SRBUFFER_TO_SRMODEL_TASK_PRIORITY 4
TaskHandle_t srbuffer_to_srmodel_handle;
// 将esp_to_sr_buffer缓冲区的数据喂给sr模型的任务执行函数
void App_Audio_SRBufToSRModelTaskFunc(void *args);

// 将语音识别之后的数据传输到sr_to_encoder_buffer缓冲区任务相关宏定义
#define SR_TO_ENCODERBUF_TASK_NAME "sr2encoderbuf"
#define SR_TO_ENCODERBUF_TASK_STACKDEPTH (7) * 1024
#define SR_TO_ENCODERBUF_TASK_PRIORITY 4
TaskHandle_t sr_to_encoderbuf_handle;
// 将语音识别之后的数据传输到sr_to_encoder_buffer缓冲区任务执行函数
void App_Audio_SRToEncoderBufferTaskFunc(void *args);

// 将sr_to_encoder_buffer缓冲区音频数据进行编码任务相关宏定义
#define ENCODER_TASK_NAME "encoder"
#define ENCODER_TASK_STACKDEPTH (25) * 1024
#define ENCODER_TASK_PRIORITY 4
TaskHandle_t encoder_audio_handle;
// 将sr_to_encoder_buffer缓冲区音频数据进行编码任务执行函数
void App_Audio_EncoderAudioTaskFunc(void *args);

// 将encoder_to_ws_buffer缓冲区音频数据通过websocket发送出去的任务相关宏定义
#define ENCODER_TO_WS_TASK_NAME "encoder2ws"
#define ENCODER_TO_WS_TASK_STACKDEPTH (10) * 1024
#define ENCODER_TO_WS_TASK_PRIORITY 4
TaskHandle_t encoder_to_ws_handle;
// 将encoder_to_ws_buffer缓冲区音频数据通过websocket发送出去的任务执行函数
void App_Audio_EncoderToWSTaskFunc(void *args);

// 将ws_to_decoder_buffer缓冲区音频数据进行解码任务相关宏定义
#define DECODER_TASK_NAME "decoder"
#define DECODER_TASK_STACKDEPTH (25) * 1024
#define DECODER_TASK_PRIORITY 5
TaskHandle_t decoder_audio_handle;
// 将ws_to_decoder_buffer缓冲区音频数据进行解码任务执行函数
void App_Audio_DecoderAudioTaskFunc(void *args);

/**
 * @brief 创建所需的ring缓冲区
 *
 */
static void App_Audio_CreateNeedRingBuffer(void)
{
    // 1、创建音频数据从esp32到语音识别模块的缓冲区（字节流方式存储）
    esp_to_sr_buffer = xRingbufferCreateWithCaps((15) * 1024, RINGBUF_TYPE_BYTEBUF, MALLOC_CAP_SPIRAM);
    // 2、创建音频数据从语音识别模块到编码器的缓冲区（字节流方式存储）
    sr_to_encoder_buffer = xRingbufferCreateWithCaps((15) * 1024, RINGBUF_TYPE_BYTEBUF, MALLOC_CAP_SPIRAM);
    // 3、创建音频数据从编码器到websocket的缓冲区（不能拆分的块存储）
    encoder_to_ws_buffer = xRingbufferCreateWithCaps((15) * 1024, RINGBUF_TYPE_NOSPLIT, MALLOC_CAP_SPIRAM);
    // 4、创建音频数据从websocket到解码器的缓冲区（不能拆分的块存储）
    ws_to_decoder_buffer = xRingbufferCreateWithCaps((40) * 1024, RINGBUF_TYPE_NOSPLIT, MALLOC_CAP_SPIRAM);
}

/**
 * @brief 从ringbuffer中读取指定个数的字节数据
 *
 * @param read_datas 读取到的数据存放的地方
 * @param read_len 读取的字节个数
 */
static void App_Audio_ReadRingBufferDataByteFrame(RingbufHandle_t ringbuffer_handle, uint8_t *read_datas, size_t read_len)
{
    size_t len = 0;
    size_t index = 0;
    uint8_t *read_buffer = NULL;
    while (read_len > 0)
    {
        // 读取ringbuffer中的数据，并将其传到外部的存储空间
        read_buffer = (uint8_t *)xRingbufferReceiveUpTo(ringbuffer_handle, &len, portMAX_DELAY, read_len);
        memcpy(read_datas + index, read_buffer, len);
        index += len;
        read_len -= len;
        len = 0;
        // 释放当次获取到的数据的内存
        vRingbufferReturnItem(ringbuffer_handle, read_buffer);
    }
}

/**
 * @brief 初始化语音模块
 *
 */
void App_Audio_Init(void)
{
    // 0、创建所需互斥锁
    sr_feed_mutex = xSemaphoreCreateMutex();
    execute_fsm_mutex = xSemaphoreCreateMutex();

    // 1、创建所需的所有ringbuffer缓冲区
    App_Audio_CreateNeedRingBuffer();
    // 1.1、初始化ES8311模块并开始
    Inf_ES8311_Init();
    Inf_ES8311_Open();
    // 1.2、初始化语音识别模块
    Inf_SR_Init();
    // 1.3、初始化编码器
    Inf_Encoder_Init();
    // 1.4、初始化解码器
    Inf_Decoder_Init();

    // 2、创建一个将Es8311音频数据存放至esp_to_sr_buffer缓冲区的任务
    xTaskCreateWithCaps(App_Audio_Es8311AudioToSRBufferTaskFunc, ES8311AUDIO_TO_SRBUFFER_TASK_NAME, ES8311AUDIO_TO_SRBUFFER_TASK_STACKDEPTH, NULL, ES8311AUDIO_TO_SRBUFFER_TASK_PRIORITY, &es8311Audio_to_sr_handle, MALLOC_CAP_SPIRAM);

    // 3.1、创建将es8311的语音数据喂给sr模型的任务
    xTaskCreatePinnedToCoreWithCaps(App_Audio_SRBufToSRModelTaskFunc, SRBUFFER_TO_SRMODEL_TASK_NAME, SRBUFFER_TO_SRMODEL_TASK_STACKDEPTH, NULL, SRBUFFER_TO_SRMODEL_TASK_PRIORITY, &srbuffer_to_srmodel_handle, 1, MALLOC_CAP_SPIRAM);

    // 4、创建将语音识别之后的数据传输到sr_to_encoder_buffer缓冲区任务
    xTaskCreateWithCaps(App_Audio_SRToEncoderBufferTaskFunc, SR_TO_ENCODERBUF_TASK_NAME, SR_TO_ENCODERBUF_TASK_STACKDEPTH, NULL, SR_TO_ENCODERBUF_TASK_PRIORITY, &sr_to_encoderbuf_handle, MALLOC_CAP_SPIRAM);

    // 5、将sr_to_encoder_buffer缓冲区音频数据进行编码任务（编码任务放置在核心1进行）
    xTaskCreatePinnedToCoreWithCaps(App_Audio_EncoderAudioTaskFunc, ENCODER_TASK_NAME, ENCODER_TASK_STACKDEPTH, NULL, ENCODER_TASK_PRIORITY, &encoder_audio_handle, 1, MALLOC_CAP_SPIRAM);

    // 6、将encoder_to_ws_buffer缓冲区音频数据通过websocket发送出去的任务相关宏定义
    xTaskCreate(App_Audio_EncoderToWSTaskFunc, ENCODER_TO_WS_TASK_NAME, ENCODER_TO_WS_TASK_STACKDEPTH, NULL, ENCODER_TO_WS_TASK_PRIORITY, &encoder_to_ws_handle);

    // 7、将ws_to_decoder_buffer缓冲区音频数据进行解码任务（解码任务放置在核心1进行）
    xTaskCreatePinnedToCoreWithCaps(App_Audio_DecoderAudioTaskFunc, DECODER_TASK_NAME, DECODER_TASK_STACKDEPTH, NULL, DECODER_TASK_PRIORITY, &decoder_audio_handle, 1, MALLOC_CAP_SPIRAM);
}

// 将ES8311数据存放至esp_to_sr_buffer缓冲区的任务执行函数
void App_Audio_Es8311AudioToSRBufferTaskFunc(void *args)
{
    MY_LOGD("负责将es8311数据存放至esp_to_sr_buffer缓冲区的任务启动...");
    uint8_t es8311_read_buffer[512] = {0}; // 读取es8311数据的存放地方
    while (1)
    {
        // 1、获取到ES8311产生的数据并将该数据写入到esp_to_sr_buffer缓冲区，
        if (Inf_ES8311_ReadDatas(es8311_read_buffer, 512) == Com_OK)
        {
            // 1.2、将读取到的音频数据存放至esp_to_sr_buffer缓冲区
            xRingbufferSend(esp_to_sr_buffer, (void *)es8311_read_buffer, 512, 1000);
        }
        vTaskDelay(1);
    }
}

// 将esp_to_sr_buffer缓冲区的数据喂给sr模型的任务执行函数
void App_Audio_SRBufToSRModelTaskFunc(void *args)
{
    MY_LOGD("将esp_to_sr_buffer缓冲区的数据喂给sr模型任务启动");
    int chunk_size = Inf_SR_GetFeedChunkSize();                      // 喂给模型的数据的个数
    int channel_num = Inf_SR_GetFeedChannelNum();                    // 喂给模型数据所需的通道个数
    int need_byte_num = channel_num * chunk_size * sizeof(uint16_t); // 喂给模型所需的总字节个数
    // 申请输入音频数据所需的空间
    int16_t *feed_buff = (int16_t *)heap_caps_malloc(need_byte_num, MALLOC_CAP_SPIRAM);
    while (1)
    {
        // 0-0、拿到喂给sr数据的锁
        xSemaphoreTake(sr_feed_mutex, portMAX_DELAY);
        // 1、去esp_to_sr_buffer缓冲区取出数据喂给sr模型
        App_Audio_ReadRingBufferDataByteFrame(esp_to_sr_buffer, (uint8_t *)feed_buff, (size_t)need_byte_num); // 从缓冲区读取数据
        Inf_SR_FeedDatas(feed_buff);
        // 0-1、释放喂给sr数据的锁
        xSemaphoreGive(sr_feed_mutex);
        vTaskDelay(1);
    }
}

// 将语音识别之后的数据传输到sr_to_encoder_buffer缓冲区任务执行函数
void App_Audio_SRToEncoderBufferTaskFunc(void *args)
{
    MY_LOGD("将语音识别之后的数据传输到sr_to_encoder_buffer任务启动");
    afe_fetch_result_t *fetch_data;
    vad_state_t last_vad_state = VAD_SILENCE; // 记录上一次的状态，是在说话还是没有在说话
    while (1)
    {
        // 1、获取模型输出的数据
        Inf_SR_FetchDatas(&fetch_data);

        // 2、检测是否匹配到唤醒词
        if (fetch_data->wakeup_state == WAKENET_DETECTED)
        {
            MY_LOGW("唤醒词");
            // 匹配到了唤醒词
            xSemaphoreTake(execute_fsm_mutex, portMAX_DELAY); // 0-0、拿到执行状态机的锁
            // 0、更改当前事件为唤醒词事件WAKEUP_WORD
            current_xiaozhi_audio_event = WAKEUP_WORD;
            // 1、调用状态转移函数
            App_CommunicationXIAOZHI_AudioFSM();
            xSemaphoreGive(execute_fsm_mutex); // 0-1、释放执行状态机的锁

            // 将小智唤醒标记置为true
            xiaozhi_wakeup_flag = true;
            last_vad_state = VAD_SILENCE;
        }
        // 3、检测，当语音模块在说话和不说话之间变换之后，执行这个状态转移执行回调
        if (xiaozhi_wakeup_flag && last_vad_state != fetch_data->vad_state)
        {
            // 发生了语音检测到说话或者没有说话的状态转移
            last_vad_state = fetch_data->vad_state;
            if (last_vad_state == VAD_SPEECH)
            {
                MY_LOGD("静音->说话👇");
                if (wait_xiaozhi_speak_flag != 1)
                {
                    xSemaphoreTake(execute_fsm_mutex, portMAX_DELAY); // 0-0、拿到执行状态机的锁
                    // 0、更改当前事件为唤醒词事件USER_START
                    current_xiaozhi_audio_event = USER_START;
                    // 1、调用状态转移函数
                    App_CommunicationXIAOZHI_AudioFSM();
                    xSemaphoreGive(execute_fsm_mutex); // 0-1、释放执行状态机的锁
                }
            }
            else
            {
                MY_LOGW("说话->静音👆");
                if (current_xiaozhi_audio_state == USER_SPEAKING)
                {
                    wait_xiaozhi_speak_flag = 1;
                }
                xSemaphoreTake(execute_fsm_mutex, portMAX_DELAY); // 0-0、拿到执行状态机的锁
                // 0、更改当前事件为唤醒词事件USER_STOP
                current_xiaozhi_audio_event = USER_STOP;
                // 1、调用状态转移函数
                App_CommunicationXIAOZHI_AudioFSM();
                xSemaphoreGive(execute_fsm_mutex); // 0-1、释放执行状态机的锁
            }
        }
        // 4、只有在唤醒状态并且当前处于说话状态并且小智没在说话的时候，才会将麦克风数据放入与编码器连接的缓冲区sr_to_encoder_buffer中
        if (xiaozhi_wakeup_flag && current_xiaozhi_audio_state == USER_SPEAKING)
        {
            // MY_LOGD("激活语音并在说话");
            // if vad cache is exists, please attach the cache to the front of processed_audio to avoid data loss
            if (fetch_data->vad_cache_size > 0)
            {
                // 将数据存放至缓冲区
                xRingbufferSend(sr_to_encoder_buffer, fetch_data->vad_cache, fetch_data->vad_cache_size, 0);
            }
            xRingbufferSend(sr_to_encoder_buffer, fetch_data->data, fetch_data->data_size, 0);
        }

        vTaskDelay(1);
    }
}

// 将sr_to_encoder_buffer缓冲区音频数据进行编码任务执行函数
void App_Audio_EncoderAudioTaskFunc(void *args)
{
    MY_LOGD("将sr_to_encoder_buffer缓冲区音频数据进行编码任务启动");
    // 1、获取编码一帧音频所需的容器大小
    int pcm_size = 0, opus_size = 0;
    Inf_Encoder_GetFrameSize(&pcm_size, &opus_size);
    // 2、申请相对应大小的容器
    uint8_t *pcm_data = (uint8_t *)heap_caps_malloc(pcm_size, MALLOC_CAP_SPIRAM);
    uint8_t *opus_data = (uint8_t *)heap_caps_malloc(opus_size, MALLOC_CAP_SPIRAM);
    // 3、实际编码之后的opus数据字节个数
    int encoded_bytes = 0;
    while (1)
    {
        // 1、从sr_to_encoder_buffer取出数据
        App_Audio_ReadRingBufferDataByteFrame(sr_to_encoder_buffer, pcm_data, pcm_size);

        // 2、将读取后的pcm数据交给编码器进行编码
        if (Inf_Encoder_Encoding(pcm_data, opus_data, pcm_size, opus_size, &encoded_bytes) == Com_OK && pcm_data && opus_data)
        {
            // 3、将编码好的数据存放至encoder_to_ws_buffer缓冲区
            xRingbufferSend(encoder_to_ws_buffer, opus_data, encoded_bytes, 0);
        }
        else
        {
            MY_LOGE("在将pcm数据编码的过程中出现错误");
        }
        vTaskDelay(1);
    }
}

// 将encoder_to_ws_buffer缓冲区音频数据通过websocket发送出去的任务执行函数
void App_Audio_EncoderToWSTaskFunc(void *args)
{
    MY_LOGD("将编码后的音频数据通过ws发送至小智服务器任务启动");
    size_t read_buffer_byte_len;
    uint8_t *read_ringbuf_datas;
    while (1)
    {
        // 1、阻塞等待读取encoder_to_ws_buffer中编码好的数据
        read_ringbuf_datas = (uint8_t *)xRingbufferReceive(encoder_to_ws_buffer, &read_buffer_byte_len, portMAX_DELAY);
        // 2、只有当前状态为用户说话的时候，才会把从缓冲读取的数据通过websocket发送出去
        if (current_xiaozhi_audio_state == USER_SPEAKING)
        {
            Dri_Websocket_SendMessage(WS_BIN_MESSAGE, (char *)read_ringbuf_datas, read_buffer_byte_len);
        }
        // 3、回收内存
        vRingbufferReturnItem(encoder_to_ws_buffer, read_ringbuf_datas);
        vTaskDelay(1);
    }
}

// 将ws_to_decoder_buffer缓冲区音频数据进行解码任务执行函数
void App_Audio_DecoderAudioTaskFunc(void *args)
{
    MY_LOGD("音频解码任务启动(ws->解码器)");
    uint8_t *read_ringbuf_datas = NULL;
    size_t read_ringbuf_datas_len = 0; // 从环形缓冲区读取的数据大小（单位字节）
    uint8_t *decoder_out_datas = NULL; // 解码之后的数据存放地
    int decoder_out_datas_len = 0;
    uint8_t *box_buffer = NULL;

    /*缓冲状态控制变量*/
    bool is_buffering = true; // 此标志代表开始攒数据
    int PRE_BUFFER_COUNT = 6;
    UBaseType_t items_waiting = 0;
    while (1)
    {
        /*0、如果处于缓冲状态，检查数据量是否足够*/
        if (is_buffering)
        {
            /*获取当前缓冲区里有多少个数据包*/
            vRingbufferGetInfo(ws_to_decoder_buffer, NULL, NULL, NULL, NULL, &items_waiting);
            if (items_waiting < PRE_BUFFER_COUNT)
            {
                /*数据还不够，先休息 10ms，让 WebSocket 多收点数据进来*/
                vTaskDelay(pdMS_TO_TICKS(10));
                continue; /*跳过本次解码，继续积攒*/
            }
            else
            {
                /*数据攒够了，关闭缓冲状态，开始连续播放*/
                is_buffering = false;
                // MY_LOGI("缓冲完成，开始播放...");
            }
        }

        // 1、从ws_to_decoder_buffer环形缓冲中取出数据
        read_ringbuf_datas = (uint8_t *)xRingbufferReceive(ws_to_decoder_buffer, &read_ringbuf_datas_len, portMAX_DELAY);
        box_buffer = read_ringbuf_datas;
        // MY_LOGD("XZaudio");
        // 2、将取出的数据进行解码，并通过扬声器播放
        if (Inf_Decoder_DecoderFrame(box_buffer, read_ringbuf_datas_len, &decoder_out_datas, &decoder_out_datas_len) == Com_OK)
        {
            Inf_ES8311_WriteDatas(decoder_out_datas, decoder_out_datas_len);
            Inf_Decoder_FreeDecoderOutMemory(); // 释放解码之后的内存
        }
        else
        {
            MY_LOGE("解码出现错误");
        }

        // 3、回收内存
        vRingbufferReturnItem(ws_to_decoder_buffer, read_ringbuf_datas);
        decoder_out_datas_len = 0;

        /****重新缓冲逻辑：如果播完发现没数据了，进入缓冲模式防止卡顿*/
        vRingbufferGetInfo(ws_to_decoder_buffer, NULL, NULL, NULL, NULL, &items_waiting);
        if (items_waiting == 0)
        {
            is_buffering = true;
        }
        vTaskDelay(1);
    }
}
