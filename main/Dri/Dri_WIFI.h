#ifndef __DRI_WIFI_H__
#define __DRI_WIFI_H__

#include "stdint.h"

// wifi连接成功回调函数
typedef void (*WifiConnectCBFunc)(void);
// 显示配网二维码数据的回调函数
typedef void (*ShowConnectWifiQRCBFunc)(char *);

/**
 * @brief WIFI的初始化函数
 *
 */
void Dri_WIFI_Init(void);

/**
 * @brief 擦除wifi的配置信息
 *
 */
void Dri_WIFI_ClearWIFIConfig(void);

/**
 * @brief 注册wifi连接成功的回调函数
 *
 * @param cb
 */
void Dri_WIFI_RegisterWIFIConnectSuccessCB(WifiConnectCBFunc cb);

/**
 * @brief 注册显示wifi配网二维码的回调函数
 *
 * @param cb
 */
void Dri_WIFI_RegisterShowConnectWIFIQRCB(ShowConnectWifiQRCBFunc show_conWifi_cb);

#endif /* __DRI_WIFI_H__ */