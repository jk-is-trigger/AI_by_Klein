#include "Dri_HTTPClient.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "Common_Debug.h"
#include "cJSON.h"

#include "esp_http_client.h"
#include "esp_crt_bundle.h"

// 申请本地的接收HTTP数据的缓冲区（单次）
char *local_response_buffer = NULL;
// HTTP客户端句柄
esp_http_client_handle_t http_client_handle = NULL;
// HTTP接收数据处理函数指针
HttpReceiveDataCB http_receive_data_handle_func = NULL;
// HTTP连接错误回调
HttpErrorCB http_error_handle_func = NULL;

static esp_err_t _http_event_handler(esp_http_client_event_t *evt);

/**
 * @brief 初始化HTTP客户端
 *
 */
void Dri_HTTPClient_Init(void)
{
    // 1、配置http客户端
    // 1.1、申请本地的接收HTTP数据的缓冲区（单次）
    local_response_buffer = (char *)heap_caps_malloc((128 + 1) * sizeof(char), MALLOC_CAP_SPIRAM);
    /**
     * NOTE: All the configuration parameters for http_client must be spefied either in URL or as host and path parameters.
     * If host and path parameters are not set, query parameter will be ignored. In such cases,
     * query parameter should be specified in URL.
     *
     * If URL as well as host and path parameters are specified, values of host and path will be considered.
     */
    esp_http_client_config_t config = {
        .host = "http://www.baidu.com/",            // 初始化需要必须要有一个值，后面的发送请求等可以对其修改
        .path = "/get",                             // 初始化需要必须要有一个值，后面的发送请求等可以对其修改
        .event_handler = _http_event_handler,       // HTTP事件处理回调函数
        .user_data = local_response_buffer,         // 将本地缓冲传出去以获取响应数据
        .crt_bundle_attach = esp_crt_bundle_attach, // 让esp自动生成https证书
        .disable_auto_redirect = true,              // 关闭自动重定向
    };
    http_client_handle = esp_http_client_init(&config);
    if (http_client_handle == NULL)
    {
        MY_LOGE("HTTP客户端初始化失败");
    }
}

/**
 * @brief 提供注册http接收到数据的回调函数
 *
 * @param cb 要注册的函数名
 */
void Dri_HTTPClient_RegisterReceiveDataHandleCallBack(HttpReceiveDataCB cb)
{
    http_receive_data_handle_func = cb;
}

/**
 * @brief 提供注册http连接错误的处理回调函数
 *
 * @param cb 要注册的函数名
 */
void Dri_HTTPClient_RegisterErrorHandleCallBack(HttpErrorCB cb)
{
    http_error_handle_func = cb;
}

/**
 * @brief 为post请求添加请求头信息
 *
 * @param post_request_header_key 请求头信息的key
 * @param post_request_header_value 请求头信息的value
 * @return Com_Status 返回添加状态
 */
Com_Status Dri_HTTPClient_AddPOSTRequestHeaderInfo(char *post_request_header_key, char *post_request_header_value)
{
    if (post_request_header_key == NULL || post_request_header_value == NULL)
    {
        return Com_ERROR;
    }
    esp_err_t err = esp_http_client_set_header(http_client_handle, post_request_header_key, post_request_header_value);
    if (err != ESP_OK)
    {
        MY_LOGE("post请求头信息添加失败");
        return Com_ERROR;
    }
    return Com_OK;
}

/**
 * @brief 发送POST请求，这个函数在调用之前，必须先调用Dri_HTTPClient_AddPOSTRequestHeaderInfo为post请求添加请求头信息
 *
 * @param url 目标url地址
 * @param post_request_body POST请求体携带的数据，这个数据格式为json数据格式
 * @return Com_Status 请求发送成功返回Com_OK，失败返回Com_ERROR
 */
Com_Status Dri_HTTPClient_SendPOSTRequest(char *url, char *post_request_body)
{
    // POST请求相关配置
    if (http_client_handle)
    {
        esp_http_client_set_url(http_client_handle, url);
        esp_http_client_set_method(http_client_handle, HTTP_METHOD_POST);

        // 设置post请求体数据
        esp_http_client_set_post_field(http_client_handle, post_request_body, strlen(post_request_body));
        // 发起请求
        esp_err_t err = esp_http_client_perform(http_client_handle);
        if (err == ESP_OK)
        {
            MY_LOGI("HTTP POST Status = %d, content_length = %" PRId64,
                    esp_http_client_get_status_code(http_client_handle),
                    esp_http_client_get_content_length(http_client_handle));
            return Com_OK;
        }
        else
        {
            MY_LOGE("HTTP POST request failed: %s", esp_err_to_name(err));
            return Com_ERROR;
        }
    }
    else
    {
        MY_LOGE("HTTP的POST请求发送失败");
        return Com_ERROR;
    }
    return Com_ERROR;
}

/**
 * @brief 关闭http连接
 *
 * @return Com_Status
 */
Com_Status Dri_HTTPClient_CloseConnect(void)
{
    esp_err_t err = esp_http_client_close(http_client_handle);
    err = esp_http_client_cleanup(http_client_handle);
    if (err != ESP_OK)
    {
        return Com_ERROR;
    }
    return Com_OK;
}

/**
 * @brief HTTP事件处理函数
 *
 * @param evt
 * @return esp_err_t
 */
static esp_err_t _http_event_handler(esp_http_client_event_t *evt)
{
    static char *output_buffer; // Buffer to store response of http request from event handler
    static int output_len;      // Stores number of bytes read
    switch (evt->event_id)
    {
    case HTTP_EVENT_ERROR:
        MY_LOGD("HTTP_EVENT_ERROR");
        // 当出现错误的时候将申请的内存进行释放
        free(output_buffer);
        output_buffer = NULL;
        output_len = 0;
        if (http_error_handle_func)
        {
            http_error_handle_func();
        }
        break;
    case HTTP_EVENT_ON_CONNECTED:
        MY_LOGD("HTTP_EVENT_ON_CONNECTED");
        break;
    case HTTP_EVENT_HEADER_SENT:
        MY_LOGD("HTTP_EVENT_HEADER_SENT");
        break;
    case HTTP_EVENT_ON_HEADER:
        MY_LOGD("HTTP_EVENT_ON_HEADER, key=%s, value=%s", evt->header_key, evt->header_value);
        // 当接收到响应的头信息时，去检索Content-Length的长度，这是回应的post类型响应体的数据长度，需要根据这个数据长度去建立相对应大小的缓冲区
        if (strcmp(evt->header_key, "Content-Length") == 0)
        {
            // 检索到了响应体的数据长度,使用动态分配内存
            size_t space_size;
            sscanf(evt->header_value, "%u", &space_size);
            output_buffer = heap_caps_malloc((space_size + 1) * sizeof(char), MALLOC_CAP_SPIRAM);
            output_len = 0;
        }
        break;
    case HTTP_EVENT_ON_DATA:
        MY_LOGD("HTTP_EVENT_ON_DATA, len=%d", evt->data_len);
        memcpy(output_buffer + output_len, (char *)evt->data, evt->data_len);
        output_len += evt->data_len;
        break;
    case HTTP_EVENT_ON_FINISH:
        MY_LOGD("HTTP_EVENT_ON_FINISH");
        // 如果用户创建了接收数据的处理函数，则对其运行
        if (http_receive_data_handle_func)
        {
            http_receive_data_handle_func(output_buffer, output_len);
        }
        // 释放动态申请的内存
        if (output_buffer != NULL)
        {
            free(output_buffer);
            output_buffer = NULL;
            output_len = 0;
        }
        break;
    case HTTP_EVENT_DISCONNECTED:
        MY_LOGI("HTTP_EVENT_DISCONNECTED");
        // 当中途断开连接的时候将申请的内存进行释放
        free(output_buffer);
        output_buffer = NULL;
        output_len = 0;
        break;
    case HTTP_EVENT_REDIRECT:
        MY_LOGD("HTTP_EVENT_REDIRECT");
        break;
    }
    return ESP_OK;
}