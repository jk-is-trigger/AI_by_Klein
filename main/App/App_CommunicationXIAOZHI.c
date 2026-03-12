#include "App_CommunicationXIAOZHI.h"
#include "Dri_Websocket.h"
#include "Common_Debug.h"
#include "Inf_IOT.h"
#include "Inf_LedStrip.h"
#include "Inf_ES8311.h"
#include "App_Display.h"
#include "cJSON.h"

static void App_CommunicationXIAOZHI_ReceiveDataHandle(char *datas, int datas_len, Websocket_MessageType msg_type); // websocket接收到数据的回调处理函数
static void App_CommunicationXIAOZHI_ConnectSuccessHandle(void);                                                    // websocket的连接成功事件回调处理函数
static void App_CommunicationXIAOZHI_DisConnectHandle(void);                                                        // websocket的断开连接事件回调处理函数
static void App_CommunicationXIAOZHI_ConnectErrorHandle(void);                                                      // websocket的连接错误事件回调处理函数

// 处理在与小智通信过程中的断线重连（断线重连任务）
static void App_CommunicationXIAOZHI_Reconnection(void *args);

/**
 * @brief 与小智建立连接（该函数只在上电初始化唤醒时需调用一次）
 *
 * @return Com_Status 返回连接状态
 */
Com_Status App_CommunicationXIAOZHI_ConnectionXIAOZHI(void)
{
    char *Authorization = NULL;
    if (Dri_Websocket_ClienIsConnected() == false)
    {
        // MY_LOGD("websocket是断开连接状态");
        xEventGroupWaitBits(sys_event_flag, WEBSOCKET_CONNECT_SUCCESS_FLAG, pdTRUE, pdTRUE, 0);
        // 1、配置建立连接需要的头部信息
        if (turn_off_chat_flag != true)
        {
            Authorization = (char *)heap_caps_malloc(strlen("Bearer ") + strlen(xiaozhi_server_websocket_token), MALLOC_CAP_SPIRAM);
            sprintf(Authorization, "Bearer %s", xiaozhi_server_websocket_token);
            Dri_Websocket_AppendHeader("Authorization", Authorization);
            Dri_Websocket_AppendHeader("Protocol-Version", "1");
            Dri_Websocket_AppendHeader("Device-Id", device_id);
            Dri_Websocket_AppendHeader("Client-Id", client_id);
        }
        turn_off_chat_flag = false;

        // 2、发起websocket连接
        if (Dri_Websocket_ConnectServer() == Com_ERROR)
        {
            MY_LOGE("连接小智服务器出错");
            if (Authorization)
                free(Authorization);
            return Com_ERROR;
        }

        // 3、等待websocket连接成功标志
        xEventGroupWaitBits(sys_event_flag, WEBSOCKET_CONNECT_SUCCESS_FLAG, pdTRUE, pdTRUE, portMAX_DELAY);
        if (Authorization)
            free(Authorization); // 连接成功之后将不再使用的内存进行释放
    }

    // 4、现在是连接小智服务器成功，esp属于客户端需要给小智发送hello消息
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "type", "hello");
    cJSON_AddNumberToObject(root, "version", 1);
    cJSON_AddStringToObject(root, "transport", "websocket");
    cJSON *features = cJSON_CreateObject();
    cJSON_AddBoolToObject(features, "mcp", false);
    cJSON_AddItemToObject(root, "features", features);
    cJSON *audio_params = cJSON_CreateObject();
    cJSON_AddStringToObject(audio_params, "format", "opus");
    cJSON_AddNumberToObject(audio_params, "sample_rate", 16000);
    cJSON_AddNumberToObject(audio_params, "channels", 1);
    cJSON_AddNumberToObject(audio_params, "frame_duration", 60);
    cJSON_AddItemToObject(root, "audio_params", audio_params);
    char *json_str = cJSON_PrintUnformatted(root); // 生成json字符串
    // MY_LOGD("send json data: %s", json_str);
    Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, json_str, strlen(json_str)); // 将生成的json文本数据发送至websocket服务器
    cJSON_Delete(root);
    free(json_str); // 释放对应使用的内存

    // 5、等待服务器响应hello消息
    EventBits_t event_bits = xEventGroupWaitBits(sys_event_flag, (RESPONSE_HELLO_SUCCESS_FLAG | RESPONSE_HELLO_FAIL_FLAG), pdTRUE, pdFALSE, portMAX_DELAY);
    if ((event_bits & RESPONSE_HELLO_SUCCESS_FLAG) == 0)
    {
        MY_LOGE("连接小智服务器出错");
        return Com_ERROR;
    }
    MY_LOGD("连接小智服务器成功");
    return Com_OK;
}

/**
 * @brief 向小智服务器发送唤醒词
 *
 */
void App_CommunicationXIAOZHI_SendWakeUPWord(void)
{
    // 1、向小智服务器发送唤醒词检测
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "session_id", xiaozhi_session_id);
    cJSON_AddStringToObject(root, "type", "listen");
    cJSON_AddStringToObject(root, "state", "detect");
    cJSON_AddStringToObject(root, "text", "你好,小智");
    char *json_str = cJSON_PrintUnformatted(root);                          // 生成json字符串
    Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, json_str, strlen(json_str)); // 将生成的json文本数据发送至websocket服务器
    cJSON_Delete(root);
    free(json_str); // 释放对应使用的内存
}

/**
 * @brief 向小智服务器发送中止消息
 *
 */
void App_CommunicationXIAOZHI_Abort(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "session_id", xiaozhi_session_id);
    cJSON_AddStringToObject(root, "type", "abort");
    char *json = cJSON_PrintUnformatted(root);
    Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, json, strlen(json));
    cJSON_Delete(root);
    free(json);
}

/**
 * @brief 向小智服务器发送开始监听消息
 *
 */
void App_CommunicationXIAOZHI_StartListing(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "session_id", xiaozhi_session_id);
    cJSON_AddStringToObject(root, "type", "listen");
    cJSON_AddStringToObject(root, "state", "start");
    cJSON_AddStringToObject(root, "mode", "manual");
    char *json = cJSON_PrintUnformatted(root);
    // 发出
    Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, json, strlen(json));
    cJSON_Delete(root);
    free(json);
}

/**
 * @brief 向小智服务器发送停止监听消息
 *
 */
void App_CommunicationXIAOZHI_StopListing(void)
{
    cJSON *root = cJSON_CreateObject();
    cJSON_AddStringToObject(root, "session_id", xiaozhi_session_id);
    cJSON_AddStringToObject(root, "type", "listen");
    cJSON_AddStringToObject(root, "state", "stop");
    char *json = cJSON_PrintUnformatted(root);
    Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, json, strlen(json));
    cJSON_Delete(root);
    free(json);
}

/**
 * @brief 由于连接小智需要使用websocket，所以需要将websocket初始化
 *
 */
void App_CommunicationXIAOZHI_Init(void)
{
    // 1、初始化websocket
    Dri_Websocket_Init(xiaozhi_server_websocket_url);
    // 2、创建websocket事件回调
    Dri_Websocket_RegisterEventHandleFunc(App_CommunicationXIAOZHI_ReceiveDataHandle, App_CommunicationXIAOZHI_ConnectSuccessHandle, App_CommunicationXIAOZHI_DisConnectHandle, App_CommunicationXIAOZHI_ConnectErrorHandle);
    // 3、创建一个在与小智通信时断开重连的任务，该任务负责检测到重新连接标志
    xTaskCreate(App_CommunicationXIAOZHI_Reconnection, "reconnection", (3) * 1024, NULL, 5, NULL);
}

/**
 * @brief fsm有限状态机
 *
 */
void App_CommunicationXIAOZHI_AudioFSM(void)
{
    // 2、等待了事件，根据当前状态以及事件进行状态转移
    switch (current_xiaozhi_audio_state)
    {
    case SLEEP:
        if (current_xiaozhi_audio_event == WAKEUP_WORD)
        {
            /* 此操作比较耗时，为了防止sr模型内部缓冲区爆满，在此时应剥夺喂给sr数据的行为 */
            xSemaphoreTake(sr_feed_mutex, portMAX_DELAY); /* 0-0、拿到喂给sr数据的锁 */
            // 1、开启websocket连接
            if (App_CommunicationXIAOZHI_ConnectionXIAOZHI() == Com_OK)
            {
                // 2、向小智发送唤醒词检测
                App_CommunicationXIAOZHI_SendWakeUPWord();
                current_xiaozhi_audio_state = CONNECT_SERVER;
            }
            xSemaphoreGive(sr_feed_mutex); /* 0-1、释放喂给sr数据的锁 */
        }
        break;
    case CONNECT_SERVER:
        if (current_xiaozhi_audio_event == XIAOZHI_START)
        {
            current_xiaozhi_audio_state = XIAOZHI_SPEAKING;
        }
        break;
    case XIAOZHI_SPEAKING:
        if (current_xiaozhi_audio_event == XIAOZHI_STOP)
        {
            current_xiaozhi_audio_state = AUDIO_IDLE;
        }
        else if (current_xiaozhi_audio_event == WAKEUP_WORD)
        {
            // 1、向小智发送中止消息
            App_CommunicationXIAOZHI_Abort();
            current_xiaozhi_audio_state = AUDIO_IDLE;
        }

        break;
    case AUDIO_IDLE:
        if (current_xiaozhi_audio_event == USER_START)
        {
            // 1、向小智服务器发送开始监听消息
            current_xiaozhi_audio_state = USER_SPEAKING;
            App_CommunicationXIAOZHI_StartListing();
        }
        else if (current_xiaozhi_audio_event == XIAOZHI_START)
        {
            current_xiaozhi_audio_state = XIAOZHI_SPEAKING;
        }

        break;
    case USER_SPEAKING:
        if (current_xiaozhi_audio_event == USER_STOP)
        {
            // 1、向小智服务器发送停止监听消息
            current_xiaozhi_audio_state = AUDIO_IDLE;
            App_CommunicationXIAOZHI_StopListing();
        }
        break;
    default:
        break;
    }
}

// websocket接收到数据的回调处理函数
static void App_CommunicationXIAOZHI_ReceiveDataHandle(char *datas, int datas_len, Websocket_MessageType msg_type)
{
    if (msg_type == WS_TEXT_MESSAGE)
    {
        MY_LOGD("%.*s", datas_len, datas);
        /* 一、收到的是文本的json数据 */
        // 解析json数据并拿到session_id
        // 1、解析json数据
        cJSON *root = cJSON_ParseWithLength(datas, datas_len);
        if (root == NULL)
        {
            MY_LOGE("接收到的JSON数据格式错误");
            return;
        }
        // 2、判断是不是服务器回应的hello数据，如果是
        cJSON *type = cJSON_GetObjectItemCaseSensitive(root, "type");
        if (type == NULL)
        {
            MY_LOGE("在解析小智服务器发来的数据时，无法解析到type字段");
            cJSON_Delete(root);
            return;
        }

        // 3、该类型数据是为了获取session_id
        if (strcmp(type->valuestring, "hello") == 0)
        {
            // 1、这个解析是为了获取到session_id
            cJSON *session_id = cJSON_GetObjectItemCaseSensitive(root, "session_id");
            if (session_id == NULL)
            {
                MY_LOGE("在解析小智服务器发来的数据时，无法解析到session_id字段");
                xEventGroupSetBits(sys_event_flag, RESPONSE_HELLO_FAIL_FLAG);
                cJSON_Delete(root);
                return;
            }
            memset(xiaozhi_session_id, 0, 20);
            memcpy(xiaozhi_session_id, session_id->valuestring, strlen(session_id->valuestring));
            xEventGroupSetBits(sys_event_flag, RESPONSE_HELLO_SUCCESS_FLAG);
            MY_LOGD("成功获取到session_id ：%s", xiaozhi_session_id);

            // 2、在接收到服务器发来的hello数据时，把当前系统的外设信息发送给服务器
            char *descriptors = Inf_IOT_GetDescriptors();
            char *iot_status = Inf_IOT_GetStatus();
            Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, descriptors, strlen(descriptors));
            Dri_Websocket_SendMessage(WS_TEXT_MESSAGE, iot_status, strlen(iot_status));
        }
        // 4、该类型消息是为了获取小智是否在说话的状态
        else if (strcmp(type->valuestring, "tts") == 0)
        {
            cJSON *state = cJSON_GetObjectItemCaseSensitive(root, "state");
            if (strcmp(state->valuestring, "start") == 0)
            {
                // MY_LOGD("小智说话中...");
                xSemaphoreTake(execute_fsm_mutex, portMAX_DELAY); // 0-0、拿到执行状态机的锁
                // 1、小智开始说话，将当前事件改为XIAOZHI_START
                current_xiaozhi_audio_event = XIAOZHI_START;
                // 1、调用状态转移函数
                App_CommunicationXIAOZHI_AudioFSM();
                xSemaphoreGive(execute_fsm_mutex); // 0-1、释放执行状态机的锁
                // 2、将头部显示栏显示小智说话中
                App_Display_SetTitleText("说话中");
            }
            else if (strcmp(state->valuestring, "stop") == 0)
            {
                // MY_LOGD("小智说话完成...");
                xSemaphoreTake(execute_fsm_mutex, portMAX_DELAY); // 0-0、拿到执行状态机的锁
                // 1、小智说话完成，将当前事件改为XIAOZHI_STOP
                current_xiaozhi_audio_event = XIAOZHI_STOP;
                // 1、调用状态转移函数
                App_CommunicationXIAOZHI_AudioFSM();
                xSemaphoreGive(execute_fsm_mutex); // 0-1、释放执行状态机的锁
                // 2、将头部显示栏显示空闲中，表示用户和小智都没说话
                App_Display_SetTitleText("聆听中");
                wait_xiaozhi_speak_flag = 0;
            }
            else if (strcmp(state->valuestring, "sentence_start") == 0)
            {
                // 1、获取到文字信息进行显示
                cJSON *text = cJSON_GetObjectItemCaseSensitive(root, "text");
                // 2、将小智说的话显示在屏幕上
                App_Display_SetContentText(text->valuestring);
            }
        }
        // 5、根据接收到的控制外设指令控制板子进行执行相对应操作
        else if (strcmp(type->valuestring, "iot") == 0)
        {
            // 1、解析出小智发过来的指令执行相对应的操作
            cJSON *arr = NULL;
            cJSON *commands = cJSON_GetObjectItemCaseSensitive(root, "commands");
            // 2、遍历json数组
            for (uint8_t i = 0; i < cJSON_GetArraySize(commands); i++)
            {
                arr = cJSON_GetArrayItem(commands, i);
                cJSON *name = cJSON_GetObjectItemCaseSensitive(arr, "name");
                if (strcmp(name->valuestring, "Speaker") == 0)
                {
                    // 当前的回应是扬声器的数据
                    cJSON *method = cJSON_GetObjectItemCaseSensitive(arr, "method");
                    // 设置扬声器音量
                    cJSON *parameters = cJSON_GetObjectItemCaseSensitive(arr, "parameters");
                    if (strcmp(method->valuestring, "SetVolume") == 0)
                    {
                        // 拿到参数
                        cJSON *volume = cJSON_GetObjectItemCaseSensitive(parameters, "volume");
                        // 设置音量
                        Inf_ES8311_SetVolume(volume->valueint);
                    }
                    else if (strcmp(method->valuestring, "SetMute") == 0)
                    {
                        // 开启扬声器或者关闭扬声器
                        // 拿到参数
                        cJSON *mute = cJSON_GetObjectItemCaseSensitive(parameters, "mute");
                        // 设置音量
                        Inf_ES8311_SetSilentMode((mute->valueint) ? true : false);
                    }
                }
                else if (strcmp(name->valuestring, "ScreenBacklight") == 0)
                {
                    // 当前的回应是调整屏幕背光的指令
                    cJSON *method = cJSON_GetObjectItemCaseSensitive(arr, "method");
                    cJSON *parameters = cJSON_GetObjectItemCaseSensitive(arr, "parameters");
                    if (strcmp(method->valuestring, "SetBrightness") == 0)
                    {
                        // 这里是调整背光的亮度调节，拿到参数并执行
                        cJSON *brightness = cJSON_GetObjectItemCaseSensitive(parameters, "brightness");
                        App_Display_ChangeScreenBrightness(brightness->valueint);
                    }
                }
                else if (strcmp(name->valuestring, "Led") == 0)
                {
                    // 当前的回应是灯光的指令
                    cJSON *method = cJSON_GetObjectItemCaseSensitive(arr, "method");
                    // 设置开关灯光
                    cJSON *parameters = cJSON_GetObjectItemCaseSensitive(arr, "parameters");
                    if (strcmp(method->valuestring, "SetPower") == 0)
                    {
                        // 拿到参数
                        cJSON *power = cJSON_GetObjectItemCaseSensitive(parameters, "power");
                        // 设置音量
                        if (power->valueint)
                        {
                            Inf_LedStrip_OnLight(0, 120, 120, 120);
                            Inf_LedStrip_OnLight(1, 120, 120, 120);
                            Inf_LedStrip_Refresh();
                        }
                        else
                        {
                            Inf_LedStrip_OffAllLight();
                        }
                    }
                }
            }
        }
        // 6、根据小智回复的表情进行显示
        else if (strcmp(type->valuestring, "llm") == 0)
        {
            // 获取emoji
            cJSON *emotion = cJSON_GetObjectItemCaseSensitive(root, "emotion");
            App_Display_SetEmojiText(emotion->valuestring);
        }

        cJSON_Delete(root);
    }
    else if (msg_type == WS_BIN_MESSAGE)
    {
        // MY_LOGD("%.*s", datas_len, datas);
        /* 二、收到的是二进制数据，二进制数据为音频数据，将该数据放入ws_to_decoder_buffer缓冲区 */
        xRingbufferSend(ws_to_decoder_buffer, datas, datas_len, 0);
    }
}

/**
 * @brief websocket的连接成功事件回调处理函数
 *
 */
static void App_CommunicationXIAOZHI_ConnectSuccessHandle(void)
{
    MY_LOGD("websocket连接成功");
    // 将websocket连接小智服务器成功标志组对应位置为1
    xEventGroupSetBits(sys_event_flag, WEBSOCKET_CONNECT_SUCCESS_FLAG);
}

/**
 * @brief websocket的连接错误事件回调处理函数
 *
 */
static void App_CommunicationXIAOZHI_ConnectErrorHandle(void)
{
    MY_LOGD("websocket连接错误");
    // 将websocket连接小智服务器出现错误标志组对应位置为1
    xEventGroupSetBits(sys_event_flag, WEBSOCKET_CONNECT_FAIL_FLAG);
    // 目前与小智服务器连接错误
    App_Display_SetTitleText("网络已断开...");
    App_Display_SetContentText("等待联网");
}

/**
 * @brief websocket的断开连接事件回调处理函数
 *
 */
static void App_CommunicationXIAOZHI_DisConnectHandle(void)
{
    // 由于与小智服务器断开连接了，所以这时候的小智是没有唤醒状态
    xiaozhi_wakeup_flag = false;
    // 需要把小智语音当前状态改为睡眠SLEEP
    current_xiaozhi_audio_state = SLEEP;
    turn_off_chat_flag = true;
    MY_LOGD("websocket连接断开");
    // 这时需要使用你好小智唤醒才能继续聊天，因此提醒用户使用你好小智唤醒
    App_Display_SetTitleText("空闲中...");
    App_Display_SetContentText("使用\"你好,小智\"唤醒");
}

// 处理在与小智通信过程中的断线重连（断线重连任务）
static void App_CommunicationXIAOZHI_Reconnection(void *args)
{
    MY_LOGD("负责小智重连任务启动");
    while (1)
    {
        // 1、等待连接错误和连接成功事件标记，因为连接错误代表网络出现问题，连接成功代表现在网络良好
        xEventGroupWaitBits(sys_event_flag, (WEBSOCKET_CONNECT_SUCCESS_FLAG | WEBSOCKET_CONNECT_FAIL_FLAG), pdTRUE, pdTRUE, portMAX_DELAY);

        // 2、等到了这两个标记，现在开始重新连接小智，不过这个连接不再需要发送连接头信息
        turn_off_chat_flag = true;
        current_xiaozhi_audio_state = SLEEP;
        App_Display_SetTitleText("空闲中...");
        App_Display_SetContentText("使用\"你好,小智\"唤醒");
    }
}
