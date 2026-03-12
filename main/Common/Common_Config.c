#include "Common_Config.h"

// 系统整体的事件标记组
EventGroupHandle_t sys_event_flag;
// 系统整个freeRTOS调度的锁（这个锁用于临界区）
portMUX_TYPE sys_critical_mutex = portMUX_INITIALIZER_UNLOCKED;

// 小智智能体请求头的设备唯一标识符
char device_id[18];
// 小智智能体请求头的客户端唯一标识符
char client_id[37];
// 小智服务器的url地址
char xiaozhi_server_websocket_url[40];
// 小智服务器的websocket的token
char xiaozhi_server_websocket_token[20];
// 小智是否唤醒标记
bool xiaozhi_wakeup_flag = false;
// 与小智通信的session_id
char xiaozhi_session_id[20];
// 小智语音的当前状态（默认上电喂sleep状态）
XIAOZHI_State current_xiaozhi_audio_state = SLEEP;
// 小智语音的当前事件
XIAOZHI_Event current_xiaozhi_audio_event;
// 喂给sr模型数据的锁，只有拿到该锁才可以给sr模型喂数据
SemaphoreHandle_t sr_feed_mutex;
// 小智关闭聊天标志，只有小智开启过并且退下过才会置为1，否则就是0，如果是false则证明是第一次连接
bool turn_off_chat_flag = false;
// 执行fsm状态机的锁，只有在拿到该锁的时候才可以执行状态机，保证使用当前事件执行当前状态的状态机，以免事件被改变
SemaphoreHandle_t execute_fsm_mutex;
// 为了防止在用户讲完话之后向服务器发送中止监听时状态由用户讲话到空闲过程中小智说话，出现状态转移紊乱，这里需要有一个标记位表示用户讲完，这时只有等待小智讲话，即使用户讲话也不能进行状态转移
char wait_xiaozhi_speak_flag = 0; // 当该值为1时，说明需要等待小智讲话，这时禁音-》说话事件不能进行状态转移。只有小智开始讲话或者讲完之后，禁音-》说话事件才可以进行状态转移

// 从esp32的数据到音频识别的数据缓冲区
RingbufHandle_t esp_to_sr_buffer;
// 从音频识别到编码器的数据缓冲区
RingbufHandle_t sr_to_encoder_buffer;
// 从音频编码器到websocket的数据缓冲区
RingbufHandle_t encoder_to_ws_buffer;
// 从websocket到解码器的数据缓冲区
RingbufHandle_t ws_to_decoder_buffer;
