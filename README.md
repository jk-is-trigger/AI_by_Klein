---

# AI 小智 (AIAshKetchum) 技术文档

## 一、项目概述

AI 小智是一款基于 ESP32-S3 的智能语音助手，通过 Wi-Fi 连接到小智服务器，实现语音唤醒、语音识别、语音对话和 IoT 设备控制等功能。

### 主要功能
- **语音唤醒**：通过"你好，小智"唤醒词激活设备
- **实时语音对话**：支持与小智服务器的双向语音通信
- **音频编解码**：使用 OPUS 格式进行高效的音频编解码
- **LCD 显示屏**：显示系统状态、对话内容和表情
- **Wi-Fi 配网**：通过蓝牙 BLE 进行 Wi-Fi 配网
- **IoT 控制**：支持控制扬声器、屏幕背光、LED 灯等设备

---

## 二、硬件平台

| 项目               | 配置                         |
| ------------------ | ---------------------------- |
| **主控芯片**       | ESP32-S3                     |
| **音频编解码芯片** | ES8311 (I2C + I2S)           |
| **显示屏**         | 128x64 LCD (RGB565)          |
| **LED 灯带**       | WS2812 (2 颗 LED)            |
| **麦克风**         | 模拟麦克风 (通过 ES8311 ADC) |
| **扬声器**         | 通过 ES8311 DAC 输出         |

### 引脚定义 (ES8311)
| 功能     | 引脚   |
| -------- | ------ |
| I2C_SCL  | GPIO 1 |
| I2C_SDA  | GPIO 0 |
| I2S_MCLK | GPIO 3 |
| I2S_BCLK | GPIO 2 |
| I2S_WS   | GPIO 5 |
| I2S_DOUT | GPIO 6 |
| I2S_DIN  | GPIO 4 |
| PA_EN    | GPIO 7 |

### 其他引脚
| 功能     | 引脚    |
| -------- | ------- |
| LED 灯带 | GPIO 46 |

---

## 三、软件架构

项目采用分层架构设计，分为以下层次：

```
┌─────────────────────────────────────────────────────────────┐
│                      Application Layer                       │
│  ┌──────────────┐ ┌──────────────┐ ┌──────────────────────┐ │
│  │ App_Application│ │ App_Audio    │ │ App_Communication    │ │
│  └──────────────┘ └──────────────┘ └──────────────────────┘ │
│  ┌──────────────┐ ┌──────────────┐                          │
│  │ App_Display  │ │App_Activate  │                          │
│  └──────────────┘ └──────────────┘                          │
├─────────────────────────────────────────────────────────────┤
│                       Driver Layer                          │
│  ┌──────────────┐ ┌──────────────┐ ┌──────────────────────┐ │
│  │  Dri_WIFI    │ │Dri_Websocket │ │   Dri_HTTPClient     │ │
│  └──────────────┘ └──────────────┘ └──────────────────────┘ │
├─────────────────────────────────────────────────────────────┤
│                   Infrastructure Layer                       │
│  ┌──────────────┐ ┌──────────────┐ ┌──────────────────────┐ │
│  │  Inf_ES8311  │ │   Inf_SR     │ │    Inf_Encoder       │ │
│  └──────────────┘ └──────────────┘ └──────────────────────┘ │
│  ┌──────────────┐ ┌──────────────┐ ┌──────────────────────┐ │
│  │ Inf_Decoder  │ │   Inf_LCD    │ │   Inf_LedStrip       │ │
│  └──────────────┘ └──────────────┘ └──────────────────────┘ │
│  ┌──────────────┐ ┌──────────────┐                          │
│  │   Inf_KEY    │ │   Inf_IOT    │                          │
│  └──────────────┘ └──────────────┘                          │
├─────────────────────────────────────────────────────────────┤
│                      Common Layer                           │
│  ┌──────────────┐ ┌──────────────┐                          │
│  │ Common_Config│ │ Common_Debug │                          │
│  └──────────────┘ └──────────────┘                          │
└─────────────────────────────────────────────────────────────┘
```

---

## 四、核心模块说明

### 4.1 状态机设计

系统采用有限状态机 (FSM) 管理语音交互流程：

```mermaid
graph TD
    Start((上电初始)) --> Sleep[小智睡眠状态]
    
    AnyState[任意状态] -->|网络断开| Sleep
    
    Sleep -->|检测到唤醒词| Connecting[连接服务器状态]
    Connecting -->|连接失败| Sleep
    Connecting -->|收到start事件| Speaking[小智讲话状态]
    
    Speaking -->|收到stop事件| Idle[空闲状态]
    Speaking -->|检测到唤醒词| Idle
    
    Idle -->|收到start事件| Speaking
    Idle -->|检测到人声| Listening[用户讲话状态]
    
    Listening -->|检测到静音| Idle
    Listening -->|退出指令| Sleep
```

#### 状态定义
| 状态               | 说明                   |
| ------------------ | ---------------------- |
| `SLEEP`            | 睡眠状态，未连接服务器 |
| `CONNECT_SERVER`   | 正在连接小智服务器     |
| `XIAOZHI_SPEAKING` | 小智正在说话           |
| `IDLE`             | 空闲状态，等待输入     |
| `USER_SPEAKING`    | 用户正在说话           |

#### 事件定义
| 事件            | 说明         |
| --------------- | ------------ |
| `WAKEUP_WORD`   | 检测到唤醒词 |
| `XIAOZHI_START` | 小智开始讲话 |
| `XIAOZHI_STOP`  | 小智讲话结束 |
| `USER_START`    | 用户开始讲话 |
| `USER_STOP`     | 用户讲话结束 |

### 4.2 音频数据流

音频数据在系统中通过多个 RingBuffer 进行流转：

```
┌──────────┐     ┌──────────────┐     ┌─────────────┐     ┌──────────┐
│  ES8311  │────▶│ esp_to_sr_   │────▶│     SR      │────▶│ sr_to_   │
│  (麦克风) │     │   buffer     │     │  (语音识别)  │     │ encoder_ │
└──────────┘     └──────────────┘     └─────────────┘     │  buffer  │
                                                          └────┬─────┘
                                                               │
┌──────────┐     ┌──────────────┐     ┌──────────┐            │
│  ES8311  │◀────│ ws_to_decoder│◀────│  Decoder │◀───────────┘
│ (扬声器)  │     │   _buffer    │     │ (OPUS解码)│
└──────────┘     └──────────────┘     └──────────┘         ┌──────┐
                                                           │Encoder│
                                                           │(OPUS编码)│
                                                           └──┬───┘
                                                              │
                                               ┌──────────────┘
                                               │
                         ┌─────────────┐     ┌──────────────┐
                         │  WebSocket  │◀────│ encoder_to_  │
                         │   Server    │     │   ws_buffer  │
                         └─────────────┘     └──────────────┘
```

#### 音频参数
| 参数       | 值         |
| ---------- | ---------- |
| 采样率     | 16000 Hz   |
| 采样位深   | 16 bit     |
| 通道数     | 1 (单声道) |
| 编码格式   | OPUS       |
| 帧持续时间 | 60 ms      |
| 比特率     | 9000 bps   |

### 4.3 任务设计

| 任务名称        | 优先级 | 堆栈大小 | 核心  | 功能                         |
| --------------- | ------ | -------- | ----- | ---------------------------- |
| `es8311tosr`    | 4      | 7KB      | 任意  | 读取麦克风数据到 SR Buffer   |
| `srbuf2srmodel` | 4      | 7KB      | 核心1 | 喂数据给语音识别模型         |
| `sr2encoderbuf` | 4      | 7KB      | 任意  | SR 数据转码到 Encoder Buffer |
| `encoder`       | 4      | 25KB     | 核心1 | OPUS 编码                    |
| `encoder2ws`    | 4      | 10KB     | 任意  | 发送编码数据到 WebSocket     |
| `decoder`       | 5      | 25KB     | 核心1 | OPUS 解码并播放              |

---

## 五、依赖组件

### 5.1 ESP-IDF 组件

| 组件名称                         | 版本   | 说明             |
| -------------------------------- | ------ | ---------------- |
| `espressif/esp-sr`               | ^2.3.0 | 语音识别框架     |
| `espressif/esp_codec_dev`        | ^1.5.4 | 编解码设备驱动   |
| `espressif/esp_audio_codec`      | ^2.4.1 | 音频编解码器     |
| `espressif/esp_websocket_client` | ^1.6.1 | WebSocket 客户端 |
| `espressif/esp_lvgl_port`        | ^2.7.0 | LVGL 显示框架    |
| `espressif/button`               | ^4.1.5 | 按键驱动         |
| `espressif/qrcode`               | ^0.2.0 | 二维码生成       |
| `espressif/led_strip`            | ^3.0.2 | LED 灯带驱动     |
| `78/xiaozhi-fonts`               | ^1.5.5 | 小智字体资源     |

### 5.2 分区表

```
# Name,   Type, SubType, Offset,  Size,   Flags
nvs,      data, nvs,     0x9000,  0x6000,
phy_init, data, phy,     0xf000,  0x1000,
factory,  app,  factory, 0x10000, 4M,
model,    data, ,        ,        130K,
```

---

## 六、通信协议

### 6.1 小智激活 (HTTP)

**请求 URL**: `https://api.tenclass.net/xiaozhi/ota/`

**请求头**:
```
Content-Type: application/json
User-Agent: bread-compact-wifi-1.0.1
Device-Id: <MAC地址>
Client-Id: <UUID>
```

**响应数据**:
```json
{
  "websocket": {
    "url": "wss://...",
    "token": "..."
  },
  "activation": {
    "code": "XXXXXX"
  }
}
```

### 6.2 WebSocket 通信

**连接头**:
```
Authorization: Bearer <token>
Protocol-Version: 1
Device-Id: <device_id>
Client-Id: <client_id>
```

**Hello 消息** (客户端发送):
```json
{
  "type": "hello",
  "version": 1,
  "transport": "websocket",
  "features": {
    "mcp": false
  },
  "audio_params": {
    "format": "opus",
    "sample_rate": 16000,
    "channels": 1,
    "frame_duration": 60
  }
}
```

**语音控制消息**:

| 类型     | 示例                                                    |
| -------- | ------------------------------------------------------- |
| 唤醒词   | `{"type":"listen","state":"detect","text":"你好,小智"}` |
| 开始监听 | `{"type":"listen","state":"start","mode":"manual"}`     |
| 停止监听 | `{"type":"listen","state":"stop"}`                      |
| 中止     | `{"type":"abort"}`                                      |

**IoT 控制消息** (服务器下发):
```json
{
  "type": "iot",
  "commands": [
    {
      "name": "Speaker",
      "method": "SetVolume",
      "parameters": {"volume": 50}
    }
  ]
}
```

---

## 七、编译与烧录

### 7.1 环境要求

- ESP-IDF v5.3 或更高版本
- Python 3.8+
- Git

### 7.2 编译步骤

```bash
# 1. 设置 ESP-IDF 环境
get_idf

# 2. 配置项目
idf.py set-target esp32s3
idf.py menuconfig

# 3. 编译
idf.py build

# 4. 烧录
idf.py flash

# 5. 监控输出
idf.py monitor
```

### 7.3 配置选项

在 `menuconfig` 中可以配置：
- Wi-Fi SSID 和密码
- 安全模式 (WPA2/WPA3)
- 重连次数

---

## 八、项目结构

```
AIAshKetchum/
├── main/
│   ├── main.c                    # 程序入口
│   ├── CMakeLists.txt            # 主构建配置
│   ├── idf_component.yml         # 组件依赖
│   ├── Kconfig.projbuild         # 项目配置
│   ├── Common/                   # 公共层
│   │   ├── Common_Config.c/h     # 全局配置
│   │   └── Common_Debug.c/h      # 调试工具
│   ├── Dri/                      # 驱动层
│   │   ├── Dri_WIFI.c/h          # Wi-Fi 驱动
│   │   ├── Dri_Websocket.c/h     # WebSocket 驱动
│   │   └── Dri_HTTPClient.c/h    # HTTP 客户端
│   ├── Inf/                      # 基础设施层
│   │   ├── Inf_ES8311.c/h        # ES8311 音频芯片
│   │   ├── Inf_SR.c/h            # 语音识别
│   │   ├── Inf_Encoder.c/h       # OPUS 编码
│   │   ├── Inf_Decoder.c/h       # OPUS 解码
│   │   ├── Inf_LCD.c/h           # LCD 显示
│   │   ├── Inf_LedStrip.c/h      # LED 灯带
│   │   ├── Inf_KEY.c/h           # 按键
│   │   ├── Inf_IOT.c/h           # IoT 描述
│   │   ├── descriptors.txt       # 外设描述
│   │   └── iot_status.txt        # 外设状态
│   └── App/                      # 应用层
│       ├── App_Application.c/h   # 应用主逻辑
│       ├── App_ActivateXIAOZHI.c/h # 小智激活
│       ├── App_CommunicationXIAOZHI.c/h # 通信管理
│       ├── App_Audio.c/h         # 音频管理
│       └── App_Display.c/h       # 显示管理
├── CMakeLists.txt                # 项目构建配置
├── partitions.csv                # 分区表
├── dependencies.lock             # 依赖锁定
└── README.md                     # 项目说明
```

---

## 九、支持的 IoT 设备

系统支持以下 IoT 设备控制：

| 设备                | 方法            | 参数                |
| ------------------- | --------------- | ------------------- |
| **Speaker**         | `SetVolume`     | `volume: 0-100`     |
|                     | `SetMute`       | `mute: true/false`  |
| **Led**             | `SetPower`      | `power: true/false` |
|                     | `SetBrightness` | `brightness: 0-100` |
| **ScreenBacklight** | `SetPower`      | `power: true/false` |
|                     | `SetBrightness` | `brightness: 0-100` |

---

## 十、表情支持

系统支持 21 种表情显示：

| 表情名称    | 显示 |
| ----------- | ---- |
| neutral     | 😶    |
| happy       | 🙂    |
| laughing    | 😆    |
| funny       | 😂    |
| sad         | 😔    |
| angry       | 😠    |
| crying      | 😭    |
| loving      | 😍    |
| embarrassed | 😳    |
| surprised   | 😯    |
| shocked     | 😱    |
| thinking    | 🤔    |
| winking     | 😉    |
| cool        | 😎    |
| relaxed     | 😌    |
| delicious   | 🤤    |
| kissy       | 😘    |
| confident   | 😏    |
| sleepy      | 😴    |
| silly       | 😜    |
| confused    | 🙄    |

---

## 十一、调试与日志

项目使用统一的日志宏进行调试输出：

```c
MY_LOGD("调试信息");  // 调试日志
MY_LOGI("普通信息");  // 信息日志
MY_LOGW("警告信息");  // 警告日志
MY_LOGE("错误信息");  // 错误日志
```

---

## 十二、注意事项

1. **内存使用**：音频任务使用 SPIRAM (外部 PSRAM) 分配堆栈，确保 ESP32-S3 已连接 PSRAM
2. **网络要求**：需要稳定的 Wi-Fi 连接才能正常使用小智服务
3. **首次使用**：需要通过蓝牙配网并激活设备才能使用
4. **唤醒词**：默认唤醒词为"你好，小智"

---

以上是 AI 小智项目的完整技术文档，涵盖了系统架构、硬件配置、软件设计、通信协议等各个方面。



```mermaid
graph TD
    Start((上电初始)) --> Sleep[小智睡眠状态]
    AnyState[任意状态] -->|网络断开或不好| Sleep
    Sleep -->|唤醒语音开启连接| Connecting[连接服务器状态]
    Connecting -->|连接失败| Sleep
    Connecting -->|收到start| Speaking[小智讲话状态]
    Speaking -->|收到stop| Idle[空闲状态]
    Speaking -->|检测到唤醒词发送中止| Idle
    Idle -->|收到start| Speaking
    Idle -->|检测人声发送监听| Listening[用户讲话状态]
    Listening -->|检测静音发送停止| Idle
    Listening -->|使用退出指令| Sleep
```



