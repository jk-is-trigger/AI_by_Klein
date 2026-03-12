#ifndef __DRI_HTTPCLIENT_H__
#define __DRI_HTTPCLIENT_H__

#include "stddef.h"
#include "Common_Config.h"

typedef void (*HttpReceiveDataCB)(char *, int); // http接收到数据回调函数
typedef void (*HttpErrorCB)(void);              // http连接错误回调函数

/**
 * @brief 初始化HTTP客户端
 *
 */
void Dri_HTTPClient_Init(void);

/**
 * @brief 提供注册http接收到数据的回调函数
 *
 * @param cb 要注册的函数名
 */
void Dri_HTTPClient_RegisterReceiveDataHandleCallBack(HttpReceiveDataCB cb);

/**
 * @brief 提供注册http连接错误的处理回调函数
 *
 * @param cb 要注册的函数名
 */
void Dri_HTTPClient_RegisterErrorHandleCallBack(HttpErrorCB cb);

/**
 * @brief 为post请求添加请求头信息
 *
 * @param post_request_header_key 请求头信息的key
 * @param post_request_header_value 请求头信息的value
 * @return Com_Status 返回添加状态
 */
Com_Status Dri_HTTPClient_AddPOSTRequestHeaderInfo(char *post_request_header_key, char *post_request_header_value);

/**
 * @brief 发送POST请求，这个函数在调用之前，必须先调用Dri_HTTPClient_AddPOSTRequestHeaderInfo为post请求添加请求头信息
 *
 * @param url 目标url地址
 * @param post_request_body POST请求体携带的数据，这个数据格式为json数据格式
 * @return Com_Status 请求发送成功返回Com_OK，失败返回Com_ERROR
 */
Com_Status Dri_HTTPClient_SendPOSTRequest(char *url, char *post_request_body);

/**
 * @brief 关闭http连接
 *
 * @return Com_Status
 */
Com_Status Dri_HTTPClient_CloseConnect(void);

#endif /* __DRI_HTTPCLIENT_H__ */