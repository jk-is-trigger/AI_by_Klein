#include "Inf_ES8311.h"
#include "Common_Debug.h"

#include "driver/i2c_master.h"
#include "driver/i2s_std.h"
#include "driver/i2s_tdm.h"
#include "esp_codec_dev_defaults.h"
#include "es8311_codec.h"
#include "esp_codec_dev.h"

// 使用I2C的端口号，esp32s3只有两个i2c，分别是0和1
#define ES8311_I2C_PORT I2C_NUM_0
// 使用I2S的端口号，esp32s3只有两个i2S，分别是0和1
#define ES8311_I2S_PORT I2S_NUM_0
// 连接ES8311芯片的scl引脚号
#define ES8311_I2C_SCL GPIO_NUM_1
// 连接ES8311芯片的sda引脚号
#define ES8311_I2C_SDA GPIO_NUM_0
// 连接ES8311芯片的I2S的mclk引脚号
#define ES8311_I2S_MCLK GPIO_NUM_3
// 连接ES8311芯片的I2S的bclk引脚号
#define ES8311_I2S_BCLK GPIO_NUM_2
// 连接ES8311芯片的I2S的ws引脚号
#define ES8311_I2S_WS GPIO_NUM_5
// 连接ES8311芯片的I2S的dout引脚号
#define ES8311_I2S_DOUT GPIO_NUM_6
// 连接ES8311芯片的I2S的din引脚号
#define ES8311_I2S_DIN GPIO_NUM_4
// 连接ES8311芯片的PA-EN引脚号
#define ES8311_PA_EN GPIO_NUM_7

// I2C的句柄
static i2c_master_bus_handle_t i2c_bus_handle;
// I2S的发送通道句柄
static i2s_chan_handle_t tx_handle; // 在这里发送通道为扬声器的那个通道
// I2S的接收通道句柄
static i2s_chan_handle_t rx_handle; // 在这里接收通道为麦克风的那个通道
// 编码器接收设备句柄
static esp_codec_dev_handle_t play_dev;

// 上一次扬声器音量大小范围【0-100】
uint8_t last_loudspeaker_volume = 30;

/**
 * @brief 芯片所使用到的I2C初始化
 *
 */
static void Inf_ES8311_I2CInit(void)
{
    i2c_master_bus_config_t i2c_bus_config = {
        .clk_source = I2C_CLK_SRC_DEFAULT, // I2C使用默认时钟
        .i2c_port = ES8311_I2C_PORT,
        .scl_io_num = ES8311_I2C_SCL,
        .sda_io_num = ES8311_I2C_SDA,
        .glitch_ignore_cnt = 7,
        .flags.enable_internal_pullup = true, // I2C的所有引脚必须进行上拉（所有引脚都必须是开漏）

    };
    if (i2c_new_master_bus(&i2c_bus_config, &i2c_bus_handle) != ESP_OK)
    {
        MY_LOGE("I2C主设备创建失败");
    }
}

/**
 * @brief 芯片所使用到的I2S初始化
 *
 */
static void Inf_ES8311_I2SInit(void)
{
    // 配置当前主控这里的I2S角色以及I2S的端口，这里使用0号的I2S并且角色为主设备
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(ES8311_I2S_PORT, I2S_ROLE_MASTER);
    // 配置I2S基本配置
    i2s_std_config_t std_cfg = {
        .clk_cfg = I2S_STD_CLK_DEFAULT_CONFIG(16000),                            // 设置I2S的采样率为16K
        .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(16, I2S_SLOT_MODE_MONO), // 设置I2S的采样位宽，I2S通道插槽为单通道模式
        .gpio_cfg = {
            .mclk = ES8311_I2S_MCLK, // mclk引脚号
            .bclk = ES8311_I2S_BCLK, // bclk引脚号
            .ws = ES8311_I2S_WS,     // ws引脚号
            .dout = ES8311_I2S_DOUT, // dout引脚号
            .din = ES8311_I2S_DIN,   // din引脚号
        },
    };

    // 创建I2S通道
    int ret = i2s_new_channel(&chan_cfg, &tx_handle, &rx_handle);
    if (ret != ESP_OK)
    {
        MY_LOGE("创建I2S通道时出错");
    }
    // 初始化I2通道的发送模式
    ret = i2s_channel_init_std_mode(tx_handle, &std_cfg);
    if (ret != ESP_OK)
    {
        MY_LOGE("I2S发射通道初始化出错");
    }
    // 初始化I2通道的接收模式
    ret = i2s_channel_init_std_mode(rx_handle, &std_cfg);
    if (ret != ESP_OK)
    {
        MY_LOGE("I2S接收通道初始化出错");
    }
    // 使能I2S的发送通道和接收通道
    i2s_channel_enable(tx_handle);
    i2s_channel_enable(rx_handle);
}

/**
 * @brief 对相关的接口进行初始化，其中包括数据接口、控制接口、IO接口
 *
 */
static void Inf_ES8311_PortInit(void)
{
    // 初始化I2S接口
    audio_codec_i2s_cfg_t i2s_cfg = {
        .port = ES8311_I2S_PORT, // I2S使用的是哪一个
        .rx_handle = rx_handle,
        .tx_handle = tx_handle,
    };
    audio_codec_data_if_t *data_if = (audio_codec_data_if_t *)audio_codec_new_i2s_data(&i2s_cfg);

    // 初始化I2C接口
    audio_codec_i2c_cfg_t i2c_cfg = {
        .addr = ES8311_CODEC_DEFAULT_ADDR, // ES8311设备的地址
        .bus_handle = i2c_bus_handle,      // I2C外设的句柄，老版本IDF可以忽略
        .port = ES8311_I2C_PORT,           // I2C外设的端口，即使用的是哪个I2C
    };
    audio_codec_ctrl_if_t *ctrl_if = (audio_codec_ctrl_if_t *)audio_codec_new_i2c_ctrl(&i2c_cfg);

    // 初始化GPIO接口
    audio_codec_gpio_if_t *gpio_if = (audio_codec_gpio_if_t *)audio_codec_new_gpio();

    // 创建新的编码器输出和输入接口
    es8311_codec_cfg_t es8311_cfg = {
        .codec_mode = ESP_CODEC_DEV_WORK_MODE_BOTH, // 将编码器设置为输入和输出模式共存
        .ctrl_if = ctrl_if,                         // 控制接口
        .gpio_if = gpio_if,                         // gpio接口
        .pa_pin = ES8311_PA_EN,                     // 功放控制引脚
        .pa_reverted = false,                       // 不反转PA的控制逻辑
        .use_mclk = true,                           // 使用主时钟
        .digital_mic = false,                       // 不适用数字麦克风（因为此项目所使用的麦克风集成了ADC）
    };
    audio_codec_if_t *es8311_codec_if = (audio_codec_if_t *)es8311_codec_new(&es8311_cfg);

    // 创建新的输入输出编码器设备
    esp_codec_dev_cfg_t dev_cfg = {
        .codec_if = es8311_codec_if,           // 编解码接口
        .data_if = data_if,                    // 数据接口
        .dev_type = ESP_CODEC_DEV_TYPE_IN_OUT, // 音频设备类型: 播放和录音
    };
    play_dev = esp_codec_dev_new(&dev_cfg);

    // 设置输出编码器的输出大小，范围值0-100
    esp_codec_dev_set_out_vol(play_dev, last_loudspeaker_volume);
    // 设置输入编码器的输入增益大小
    esp_codec_dev_set_in_gain(play_dev, 35);
}

/**
 * @brief 初始化ES8311
 *
 */
void Inf_ES8311_Init(void)
{
    // 1、初始化I2C
    Inf_ES8311_I2CInit();
    // 2、初始化I2S
    Inf_ES8311_I2SInit();
    // 3、初始化编码器的一些接口
    Inf_ES8311_PortInit();
}

/**
 * @brief 开启编码器
 *
 */
void Inf_ES8311_Open(void)
{
    esp_codec_dev_sample_info_t fs = {
        .bits_per_sample = 16,                              // 单个通道的数据位数，这里为16，因为设置的采样深度位宽为16，采样率为16K
        .channel = 1,                                       // 通道数【因为只有一个麦克风只需要一个通道】
        .channel_mask = ESP_CODEC_DEV_MAKE_CHANNEL_MASK(0), //
        .mclk_multiple = 0,                                 // If value is 0, mclk = sample_rate * 256 If bits_per_sample is 24bit, mclk_multiple should be the multiple of 3
        .sample_rate = 16000,                               // 采样率16K
    };
    if (esp_codec_dev_open(play_dev, &fs) != ESP_OK)
    {
        MY_LOGE("开启编解码设备出错");
    }
}

/**
 * @brief 关闭编码器
 *
 */
void Inf_ES8311_Close(void)
{
    if (esp_codec_dev_close(play_dev) != ESP_CODEC_DEV_OK)
    {
        MY_LOGE("关闭编解码设备出错");
    }
}

/**
 * @brief 设置音量的大小
 *
 * @param volume 音量的大小值，数字范围在0-100
 */
void Inf_ES8311_SetVolume(int volume)
{
    last_loudspeaker_volume = volume;
    esp_codec_dev_set_out_vol(play_dev, volume);
}

/**
 * @brief 设置扬声器是否开启静音，true是开启静音，false是关闭静音
 *
 * @param is_open
 */
void Inf_ES8311_SetSilentMode(bool is_open)
{
    if (is_open)
    {
        esp_codec_dev_set_out_vol(play_dev, 0);
    }
    else
    {
        esp_codec_dev_set_out_vol(play_dev, last_loudspeaker_volume);
    }
}

/**
 * @brief 读取ES8311的数据
 *
 * @param datas 把读取到的数据存放在哪里
 * @param len 想要读取多少个字节的数据
 * @param physical_len 返回实际读取的字节个数
 * @return Com_Status 返回读取的状态
 */
Com_Status
Inf_ES8311_ReadDatas(uint8_t *datas, int len)
{
    int read_status = esp_codec_dev_read(play_dev, datas, len);
    if (read_status == ESP_CODEC_DEV_INVALID_ARG || read_status == ESP_CODEC_DEV_WRONG_STATE || read_status == ESP_CODEC_DEV_NOT_SUPPORT)
    {
        // 读取失败
        return Com_ERROR;
    }
    // 读取成功，返回实际读取到的数据字节长度
    return Com_OK;
}

/**
 * @brief 向ES8311中写入数据
 *
 * @param datas 要写入的数据
 * @param len 写入的数据的字节个数
 * @return Com_Status 返回写入数据的状态
 */
Com_Status Inf_ES8311_WriteDatas(uint8_t *datas, int len)
{
    int write_status = esp_codec_dev_write(play_dev, datas, len);
    if (write_status == ESP_CODEC_DEV_INVALID_ARG || write_status == ESP_CODEC_DEV_WRONG_STATE || write_status == ESP_CODEC_DEV_NOT_SUPPORT)
    {
        // 写入失败
        return Com_ERROR;
    }
    // 写入成功，返回写入的状态
    return Com_OK;
}
