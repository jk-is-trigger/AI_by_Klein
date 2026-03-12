#include "App_Application.h"
#include "App_ActivateXIAOZHI.h"
#include "App_CommunicationXIAOZHI.h"
#include "App_Audio.h"
#include "App_Display.h"
#include "Inf_KEY.h"
#include "Inf_LedStrip.h"
#include "Dri_WIFI.h"
#include "Common_Config.h"
#include "Common_Debug.h"

static void ButtonEventHandle(void *arg, void *usr_data);
static void WifiConnectSuccessHandle(void);
static void ShowWifiConnectQRHandle(char *qr); // 显示wifi配网二维码回调函数

/**
 * @brief 应用程序开始执行
 *
 */
void App_Application_Start(void)
{
    // 0、创建系统的事件标记组
    sys_event_flag = xEventGroupCreate();
    // 1、初始化按键，并注册按键事件处理函数
    Inf_KEY_Init();
    Inf_KEY_RegisterEventCallback(KEY1, BUTTON_SINGLE_CLICK, ButtonEventHandle);
    Inf_KEY_RegisterEventCallback(KEY1, BUTTON_LONG_PRESS_START, ButtonEventHandle);
    // 1.1、初始化屏幕
    App_Display_Init();
    // 1.2、初始化灯带
    Inf_LedStrip_Init();
    // 2、初始化WIFI，并注册WIFI连接成功事件处理函数
    Dri_WIFI_RegisterWIFIConnectSuccessCB(WifiConnectSuccessHandle);
    Dri_WIFI_RegisterShowConnectWIFIQRCB(ShowWifiConnectQRHandle);
    Dri_WIFI_Init();
    // 3、由于该应用只能在有网的前提下才能使用，因此需要阻塞等待wifi连接成功
    xEventGroupWaitBits(sys_event_flag, WIFI_CONNECT_SUCCESS_FLAG, pdTRUE, pdTRUE, portMAX_DELAY);
    // 4、激活小智
    App_ActivateXIAOZHI_Init(); // 初始化小智模块

    // 5、初始化语音模块
    App_Audio_Init();

    // 6、初始化连接小智服务器，这里的初始化连接并不是真正连接到了小智服务器，而是配置一些连接参数。是否进行websocket连接取决于语音是否进行唤醒
    App_CommunicationXIAOZHI_Init();
}

/**
 * @brief 按键的事件处理函数
 *
 * @param arg 回调函数数据
 * @param usr_data 是哪一个按键数据
 */
static void ButtonEventHandle(void *arg, void *usr_data)
{
    button_event_t event = iot_button_get_event(arg);
    if ((Key_Num)usr_data == KEY1)
    {
        if (event == BUTTON_SINGLE_CLICK)
        {
            MY_LOGD("按键1的单击");
        }
        if (event == BUTTON_LONG_PRESS_START)
        {
            MY_LOGD("按键1的长按");
            Dri_WIFI_ClearWIFIConfig();
        }
    }
    if ((Key_Num)usr_data == KEY2)
    {
    }
}

/**
 * @brief WIFI连接成功事件处理函数
 *
 */
static void WifiConnectSuccessHandle(void)
{
    MY_LOGD("WIFI连接成功");
    // 当联网成功之后应该把配网二维码删除掉
    App_Display_DeleteQRCode();
    App_Display_SetTitleText("初始化中...");
    // 将系统事件标记组的WIFI连接成功事件置为1，告知全局wifi连接成功
    xEventGroupSetBits(sys_event_flag, WIFI_CONNECT_SUCCESS_FLAG);
}
/**
 * @brief 显示wifi配网二维码回调函数
 *
 */
static void ShowWifiConnectQRHandle(char *qr)
{
    // 现在是还没配网状态，显示配网二维码
    App_Display_ShowQRCode(qr, strlen(qr));
    // 提示用户进行扫码连接wifi
    App_Display_SetTitleText("扫码连接wifi");
}
