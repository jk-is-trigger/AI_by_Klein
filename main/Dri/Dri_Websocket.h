#ifndef __DRI_WEBSOCKET_H__
#define __DRI_WEBSOCKET_H__

#include "stddef.h"
#include "stdint.h"
#include "Common_Config.h"

// websocket的消息类型
typedef enum
{
    WS_TEXT_MESSAGE, // websocket文本类型数据
    WS_BIN_MESSAGE,  // websocket二进制数据
} Websocket_MessageType;

typedef void (*WebsocketReceivedDataHandle)(char *, int, Websocket_MessageType); // websocket接收到数据的回调处理函数
typedef void (*WebsocketConnectSuccessHandle)(void);                             // websocket的连接成功事件回调处理函数
typedef void (*WebsocketDisConnectHandle)(void);                                 // websocket的断开连接事件回调处理函数
typedef void (*WebsocketConnectErrorHandle)(void);                               // websocket的连接错误事件回调处理函数

/**
 * @brief 初始化websocket客户端
 *
 * @param websocket_uri
 */
void Dri_Websocket_Init(char *websocket_uri);

/**
 * @brief 连接websocket服务器
 *
 */
Com_Status Dri_Websocket_ConnectServer(void);

/**
 * @brief 关闭连接websocket服务器
 *
 */
void Dri_Websocket_DisConnectServer(void);

/**
 * @brief websocket是否连接了服务器
 *
 * @return true 目前是连接状态
 * @return false 目前是没有连接状态
 */
bool Dri_Websocket_ClienIsConnected(void);

/**
 * @brief 对于websocket本次连接所携带的头部信息，这个函数需要在Dri_Websocket_Init初始化客户端之后在Dri_Websocket_ConnectServer连接服务器之前
 *
 * @param key
 * @param value
 */
void Dri_Websocket_AppendHeader(char *key, char *value);

/**
 * @brief websocket客户端向服务端发送数据
 *
 * @param msg_type 发送的数据的类型
 * @param datas 数据
 * @param len 数据的长度（单位字节）
 * @return Com_Status 返回发送数据的状态
 */
Com_Status Dri_Websocket_SendMessage(Websocket_MessageType msg_type, char *datas, int len);

/**
 * @brief 注册websocket事件处理函数
 *
 * @param rec_data_hanle websocket接收到数据的处理函数
 * @param connect_success_handle websocket成功连接服务器的处理函数
 * @param disconnect_handle websocket客户端与服务器断开连接的处理函数
 */
void Dri_Websocket_RegisterEventHandleFunc(WebsocketReceivedDataHandle rec_data_hanle, WebsocketConnectSuccessHandle connect_success_handle, WebsocketDisConnectHandle disconnect_handle, WebsocketConnectErrorHandle connect_error_handle);
#endif /* __DRI_WEBSOCKET_H__ */