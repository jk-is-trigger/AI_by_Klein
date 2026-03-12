#include "Dri_Websocket.h"
#include "Common_Debug.h"
#include "stdbool.h"

#include "esp_log.h"
#include "esp_websocket_client.h"
#include "esp_crt_bundle.h"

// websocket客户端句柄
static esp_websocket_client_handle_t ws_client_handle;

static WebsocketReceivedDataHandle ws_receive_data_cb = NULL;      // websocket接收到数据的回调处理函数
static WebsocketConnectSuccessHandle ws_connect_success_cb = NULL; // websocket的连接成功事件回调处理函数
static WebsocketDisConnectHandle ws_disconnect_cb = NULL;          // websocket的断开连接事件回调处理函数
static WebsocketConnectErrorHandle ws_connect_error_cb = NULL;     // websocket的连接错误事件回调处理函数

/**
 * @brief websocket事件处理函数
 *
 * @param handler_args
 * @param base
 * @param event_id
 * @param event_data
 */
static void websocket_event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data)
{
    esp_websocket_event_data_t *data = (esp_websocket_event_data_t *)event_data;
    switch (event_id)
    {
    case WEBSOCKET_EVENT_BEGIN:

        MY_LOGI("WEBSOCKET_EVENT_BEGIN");
        /* websocket开始事件 */
        break;
    case WEBSOCKET_EVENT_CONNECTED:
        MY_LOGI("WEBSOCKET_EVENT_CONNECTED");
        /* websocket连接成功事件 */
        if (ws_connect_success_cb)
        {
            ws_connect_success_cb();
        }
        break;
    case WEBSOCKET_EVENT_DISCONNECTED:
        MY_LOGI("WEBSOCKET_EVENT_DISCONNECTED");
        break;
    case WEBSOCKET_EVENT_DATA:
        // MY_LOGI("WEBSOCKET_EVENT_DATA");
        // MY_LOGI("Received opcode=%d", data->op_code);
        /* websocket收到数据 */
        if (ws_receive_data_cb)
        {
            if (data->op_code == 0x1)
            {
                // 接收到的是文本数据
                ws_receive_data_cb((char *)data->data_ptr, data->data_len, WS_TEXT_MESSAGE);
            }
            else if (data->op_code == 0x2)
            {
                // 接收到的是二进制数据
                ws_receive_data_cb((char *)data->data_ptr, data->data_len, WS_BIN_MESSAGE);
            }
        }
        break;
    case WEBSOCKET_EVENT_ERROR:
        MY_LOGI("WEBSOCKET_EVENT_ERROR");
        /* websocket错误事件 */
        if (ws_connect_error_cb)
        {
            ws_connect_error_cb();
        }
        break;
    case WEBSOCKET_EVENT_FINISH:
        MY_LOGI("WEBSOCKET_EVENT_FINISH");
        /* websocket断开连接事件 */
        if (ws_disconnect_cb)
        {
            ws_disconnect_cb();                    
        }
        break;
    }
}

/**
 * @brief 初始化websocket客户端
 *
 * @param websocket_uri
 */
void Dri_Websocket_Init(char *websocket_uri)
{
    // 1、配置websocket客户端参数
    esp_websocket_client_config_t websocket_cfg = {
        .uri = websocket_uri,                       // websocket服务器的uri地址
        .disable_auto_reconnect = false,            // 开启自动重连
        .transport = WEBSOCKET_TRANSPORT_OVER_SSL,  // 使用安全的websocket
        .crt_bundle_attach = esp_crt_bundle_attach, // 绑定证书
        .reconnect_timeout_ms = 3000,
        .network_timeout_ms = 3000,
        .task_prio = 15, // 配置websocket任务的优先级
    };
    // 2、初始化客户端
    ws_client_handle = esp_websocket_client_init(&websocket_cfg);

    // 3、注册websocket事件处理回调
    esp_websocket_register_events(ws_client_handle, WEBSOCKET_EVENT_ANY, websocket_event_handler, (void *)ws_client_handle);
}

/**
 * @brief 连接websocket服务器
 *
 */
Com_Status Dri_Websocket_ConnectServer(void)
{
    esp_err_t err = esp_websocket_client_start(ws_client_handle);
    if (err == ESP_OK)
    {
        return Com_OK;
    }
    return Com_ERROR;
}

/**
 * @brief 关闭连接websocket服务器
 *
 */
void Dri_Websocket_DisConnectServer(void)
{
    MY_LOGD("准备关闭websocket连接");
    if (Dri_Websocket_ClienIsConnected())
    {
        // 1、如果当前是连接状态则需先停止连接
        esp_websocket_client_stop(ws_client_handle);
    }
    MY_LOGD("websocket连接关闭成功");
}

/**
 * @brief websocket是否连接了服务器
 *
 * @return true 目前是连接状态
 * @return false 目前是没有连接状态
 */
bool Dri_Websocket_ClienIsConnected(void)
{
    if (ws_client_handle)
    {
        return esp_websocket_client_is_connected(ws_client_handle);
    }
    return false;
}

/**
 * @brief 对于websocket本次连接所携带的头部信息，这个函数需要在Dri_Websocket_Init初始化客户端之后在Dri_Websocket_ConnectServer连接服务器之前
 *
 * @param key
 * @param value
 */
void Dri_Websocket_AppendHeader(char *key, char *value)
{
    esp_websocket_client_append_header(ws_client_handle, key, value);
}

/**
 * @brief websocket客户端向服务端发送数据
 *
 * @param msg_type 发送的数据的类型
 * @param datas 数据
 * @param len 数据的长度（单位字节）
 * @return Com_Status 返回发送数据的状态
 */
Com_Status Dri_Websocket_SendMessage(Websocket_MessageType msg_type, char *datas, int len)
{
    if (esp_websocket_client_is_connected(ws_client_handle) == false)
    {
        MY_LOGE("没有连接服务器，无法进行数据的发送");
        return Com_ERROR;
    }
    // 1、根据消息类型进行数据的发送
    if (msg_type == WS_TEXT_MESSAGE)
    {
        esp_websocket_client_send_text(ws_client_handle, datas, len, 1000);
    }
    else if (msg_type == WS_BIN_MESSAGE)
    {
        esp_websocket_client_send_bin(ws_client_handle, datas, len, 1000);
    }
    return Com_OK;
}

/**
 * @brief 注册websocket事件处理函数
 *
 * @param rec_data_hanle websocket接收到数据的处理函数
 * @param connect_success_handle websocket成功连接服务器的处理函数
 * @param disconnect_handle websocket客户端与服务器断开连接的处理函数
 */
void Dri_Websocket_RegisterEventHandleFunc(WebsocketReceivedDataHandle rec_data_hanle, WebsocketConnectSuccessHandle connect_success_handle, WebsocketDisConnectHandle disconnect_handle, WebsocketConnectErrorHandle connect_error_handle)
{
    ws_receive_data_cb = rec_data_hanle;            // websocket接收到数据的回调处理函数
    ws_connect_success_cb = connect_success_handle; // websocket的连接成功事件回调处理函数
    ws_disconnect_cb = disconnect_handle;           // websocket的断开连接事件回调处理函数
    ws_connect_error_cb = connect_error_handle;     // websocket的连接错误事件回调处理函数
}