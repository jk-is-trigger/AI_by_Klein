#ifndef __COMMON_CONFIG_H__
#define __COMMON_CONFIG_H__

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/ringbuf.h"
#include "stdint.h"
#include "stdio.h"
#include "stdbool.h"

typedef enum
{
    Com_OK,
    Com_ERROR,
} Com_Status;

typedef enum
{
    KEY1,
    KEY2
} Key_Num;

typedef enum
{
    SILENCE_TO_SPEECH,
    SPEECH_TO_SILENCE,
} Audio_ChangeState;

// 语音小智的状态
typedef enum
{
    SLEEP,            // 小智现在处于睡眠状态，没有进行连接小智服务器，此状态是初始化状态
    CONNECT_SERVER,   // 连接服务器状态
    XIAOZHI_SPEAKING, // 小智说话状态
    IDLE,             // 空闲状态
    USER_SPEAKING,    // 用户说话状态
} XIAOZHI_State;

// 语音小智的事件
typedef enum
{
    WAKEUP_WORD,   // 唤醒词事件
    XIAOZHI_START, // 小智开始讲话事件
    XIAOZHI_STOP,  // 小智讲完话事件
    AUDIO_IDLE,    // 空闲状态
    USER_START,    // 用户开始讲话事件
    USER_STOP,     // 用户讲完话事件
} XIAOZHI_Event;

// 系统整体的事件标记组
extern EventGroupHandle_t sys_event_flag;
// 系统整个freeRTOS调度的锁（这个锁用于临界区）
extern portMUX_TYPE sys_critical_mutex;
// 小智智能体请求头的设备唯一标识符
extern char device_id[18];
// 小智智能体请求头的客户端唯一标识符
extern char client_id[37];
// 小智服务器的url地址
extern char xiaozhi_server_websocket_url[40];
// 小智服务器的websocket的token
extern char xiaozhi_server_websocket_token[20];
// 小智是否唤醒标记
extern bool xiaozhi_wakeup_flag;
// 与小智通信的session_id
extern char xiaozhi_session_id[20];
// 小智语音的当前状态（默认上电喂sleep状态）
extern XIAOZHI_State current_xiaozhi_audio_state;
// 小智语音的当前事件
extern XIAOZHI_Event current_xiaozhi_audio_event;
// 喂给sr模型数据的锁，只有拿到该锁才可以给sr模型喂数据
extern SemaphoreHandle_t sr_feed_mutex;
// 小智关闭聊天标志，只有小智开启过并且退下过才会置为1，否则就是0，如果是false则证明是第一次连接
extern bool turn_off_chat_flag;
// 执行fsm状态机的锁，只有在拿到该锁的时候才可以执行状态机，保证使用当前事件执行当前状态的状态机，以免事件被改变
extern SemaphoreHandle_t execute_fsm_mutex;
// 为了防止在用户讲完话之后向服务器发送中止监听时状态由用户讲话到空闲过程中小智说话，出现状态转移紊乱，这里需要有一个标记位表示用户讲完，这时只有等待小智讲话，即使用户讲话也不能进行状态转移
extern char wait_xiaozhi_speak_flag; // 当该值为1时，说明需要等待小智讲话，这时禁音-》说话事件不能进行状态转移。只有小智开始讲话或者讲完之后，禁音-》说话事件才可以进行状态转移

/****************************系统相关事件标记宏定义********************************* */
// WIFI连接成功标记
#define WIFI_CONNECT_SUCCESS_FLAG (1 << 0)
// 小智激活成功标记
#define XIAOZHI_ACTIVATE_SUCCESS_FLAG (1 << 1)
// 小智激活失败标记
#define XIAOZHI_ACTIVATE_FAIL_FLAG (1 << 2)
// 激活小智连接的websocket网络错误标记
#define XIAOZHI_ACTIVATE_WEBSOCKET_ERROR_FLAG (1 << 3)
// 激活小智获取到的json数据错误标记
#define XIAOZHI_ACTIVATE_DATA_ERROR_FLAG (1 << 4)
// websocket连接小智服务器成功标记
#define WEBSOCKET_CONNECT_SUCCESS_FLAG (1 << 5)
// 小智服务器响应hello成功标记
#define RESPONSE_HELLO_SUCCESS_FLAG (1 << 6)
// 小智服务器响应hello失败标记
#define RESPONSE_HELLO_FAIL_FLAG (1 << 7)
// websocket连接小智服务器失败标记（这个标记意味着小智可能在使用过程中网络出错断开了）
#define WEBSOCKET_CONNECT_FAIL_FLAG (1 << 8)

/*******************************语音模块相关缓冲区********************************** */
// 从esp32的数据到音频识别的数据缓冲区
extern RingbufHandle_t esp_to_sr_buffer;
// 从音频识别到编码器的数据缓冲区
extern RingbufHandle_t sr_to_encoder_buffer;
// 从音频编码器到websocket的数据缓冲区
extern RingbufHandle_t encoder_to_ws_buffer;
// 从websocket到解码器的数据缓冲区
extern RingbufHandle_t ws_to_decoder_buffer;

#endif /* __COMMON_CONFIG_H__ */