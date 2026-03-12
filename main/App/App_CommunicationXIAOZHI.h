#ifndef __APP_COMMUNICATIONXIAOZHI_H__
#define __APP_COMMUNICATIONXIAOZHI_H__

#include "Common_Config.h"
/**
 * @brief 由于连接小智需要使用websocket，所以需要将websocket初始化
 *
 */
void App_CommunicationXIAOZHI_Init(void);

/**
 * @brief 与小智建立连接（该函数只在上电初始化唤醒时需调用一次）
 *
 * @return Com_Status 返回连接状态
 */
Com_Status App_CommunicationXIAOZHI_ConnectionXIAOZHI(void);

/**
 * @brief 向小智服务器发送唤醒词
 *
 */
void App_CommunicationXIAOZHI_SendWakeUPWord(void);

/**
 * @brief 向小智服务器发送中止消息
 *
 */
void App_CommunicationXIAOZHI_Abort(void);

/**
 * @brief 向小智服务器发送开始监听消息
 *
 */
void App_CommunicationXIAOZHI_StartListing(void);

/**
 * @brief 向小智服务器发送停止监听消息
 *
 */
void App_CommunicationXIAOZHI_StopListing(void);

/**
 * @brief fsm有限状态机
 *
 */
void App_CommunicationXIAOZHI_AudioFSM(void);

#endif /* __APP_COMMUNICATIONXIAOZHI_H__ */