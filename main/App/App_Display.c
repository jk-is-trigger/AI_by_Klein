#include "App_Display.h"
#include "Inf_LCD.h"
#include "Common_Config.h"
#include "Common_Debug.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_lvgl_port.h"
#include "cbin_font.h"
#include "font_awesome.h"
#include "font_emoji.h"
#include "font_puhui.h"

#include "driver/ledc.h"

#define LCD_DRAW_BUFF_HEIGHT (5)
#define LCD_DRAW_BUFF_DOUBLE (0)

#define LEDC_LS_TIMER LEDC_TIMER_1
#define LEDC_LS_MODE LEDC_LOW_SPEED_MODE
#define LEDC_LS_CH0_CHANNEL LEDC_CHANNEL_0
#define LEDC_TEST_CH_NUM (1)

// 声明中文字体
LV_FONT_DECLARE(font_puhui_16_4);
/* LVGL 面板*/
static lv_display_t *lvgl_disp = NULL;
// 整个屏幕的lvgl对象
lv_obj_t *screen;
// 创建头部信息对象
lv_obj_t *title;

lv_obj_t *contentLabel;
lv_obj_t *emojiLable;

// LCD背光亮度调节句柄
ledc_channel_config_t ledc_channel;

typedef struct
{
    char *text;
    char *emoji;
} EmojiStruct;

EmojiStruct emojiList[] = {
    {"neutral", "😶"},
    {"happy", "🙂"},
    {"laughing", "😆"},
    {"funny", "😂"},
    {"sad", "😔"},
    {"angry", "😠"},
    {"crying", "😭"},
    {"loving", "😍"},
    {"embarrassed", "😳"},
    {"surprised", "😯"},
    {"shocked", "😱"},
    {"thinking", "🤔"},
    {"winking", "😉"},
    {"cool", "😎"},
    {"relaxed", "😌"},
    {"delicious", "🤤"},
    {"kissy", "😘"},
    {"confident", "😏"},
    {"sleepy", "😴"},
    {"silly", "😜"},
    {"confused", "🙄"},
};

/**
 * @brief 创建需要的lvgl组件
 *
 */
static void App_Display_CreateCompent(void)
{

    lvgl_port_lock(0);
    /*------------------创建标题------------------------*/
    // 创建一个标签
    title = lv_label_create(screen);
    // 设置标签的大小
    lv_obj_set_size(title, lv_pct(100), lv_pct(10));
    // 设置背景透明度
    lv_obj_set_style_bg_opa(title, LV_OPA_COVER, 0);
    // 设置背景色
    lv_obj_set_style_bg_color(title, lv_palette_lighten(LV_PALETTE_GREY, 1), 0);
    // 设置文字
    lv_label_set_text(title, "联网中...");
    // 设置文字的字体
    lv_obj_set_style_text_font(title, &font_puhui_16_4, 0);
    // 设置文字的对齐方式
    lv_obj_set_style_text_align(title, LV_TEXT_ALIGN_CENTER, 0);
    // 设置对齐方式
    lv_obj_set_align(title, LV_ALIGN_TOP_MID);

    /*-----------------------创建内容标签---------------------------*/
    contentLabel = lv_label_create(screen);
    // 设置文字
    lv_label_set_text(contentLabel, "");
    // 设置文字的字体
    lv_obj_set_style_text_font(contentLabel, &font_puhui_16_4, 0);
    // 设置对齐方式
    lv_obj_align(contentLabel, LV_ALIGN_CENTER, 0, 10);
    // 设置大小
    lv_obj_set_size(contentLabel, lv_pct(95), lv_pct(30));
    // 设置长文本模式[文本过长换行]
    lv_label_set_long_mode(contentLabel, LV_LABEL_LONG_MODE_WRAP);
    // 设置文字的对齐方式
    lv_obj_set_style_text_align(contentLabel, LV_TEXT_ALIGN_CENTER, 0);
    /*-----------------------创建Emoji标签--------------------------*/
    emojiLable = lv_label_create(screen);
    // 设置图片字体
    lv_obj_set_style_text_font(emojiLable, font_emoji_32_init(), 0);
    // 设置默认显示文字
    lv_label_set_text(emojiLable, "😎");
    // 显示对齐方式[居中对齐, 往上偏移50个像素]
    lv_obj_align(emojiLable, LV_ALIGN_CENTER, 0, -70);
    lvgl_port_unlock();
}

static void App_Display_BGBrightnessInit(void)
{
    // 1、配置pwm的定时器
    /*
     * Prepare and set configuration of timers
     * that will be used by LED Controller
     */
    ledc_timer_config_t ledc_timer = {
        .duty_resolution = LEDC_TIMER_10_BIT, // resolution of PWM duty（占空比使用的位数表示）
        .freq_hz = 80,                      // frequency of PWM signal
        .speed_mode = LEDC_LS_MODE,           // timer mode
        .timer_num = LEDC_LS_TIMER,           // timer index
        .clk_cfg = LEDC_USE_APB_CLK,          // Auto select the source clock
    };
    // 1.1、Set configuration of timer0 for high speed channels，生效定时器的配置
    ledc_timer_config(&ledc_timer);

    // 2、配置ledc输出pwm方波的通道配置
    ledc_channel.channel = LEDC_LS_CH0_CHANNEL; // 使用通道0作为pwm方波的输出
    ledc_channel.duty = 0;                      // 通道输出的占空比
    ledc_channel.gpio_num = PIN_NUM_BK_LIGHT;   // pwm方波的输出引脚
    ledc_channel.speed_mode = LEDC_LS_MODE;     // ledc的速度模式为正常模式
    ledc_channel.hpoint = 0;                    // 模拟通道的占空比
    ledc_channel.timer_sel = LEDC_LS_TIMER;     // 为通道选择定时器来源
    ledc_channel.flags.output_invert = 0;       // 禁用GPIO输出反转

    ledc_channel_config(&ledc_channel); // 让配置生效
}

/**
 * @brief 改变屏幕背光的亮度
 *
 * @param brightness 输入亮度程度，亮度的数值0-100
 */
void App_Display_ChangeScreenBrightness(uint8_t brightness)
{
    ledc_set_duty(ledc_channel.speed_mode, ledc_channel.channel, (uint32_t)((1023 * brightness) / 100.0));
    ledc_update_duty(ledc_channel.speed_mode, ledc_channel.channel);
}

/**
 * @brief 初始化显示屏幕模块
 *
 */
void App_Display_Init(void)
{
    // 1、初始化LCD显示屏
    Inf_LCD_Init();
    // 1.1、初始化屏幕亮度调节
    App_Display_BGBrightnessInit();
    App_Display_ChangeScreenBrightness(50);

    // 2、--------初始化LVGL-----------
    // 2.1、lvgl配置参数
    lvgl_port_cfg_t lvgl_cfg = {
        .task_priority = 4,                  /* LVGL task priority */
        .task_stack = 6 * 1024,              /* LVGL task stack size */
        .task_affinity = 1,                  /* LVGL task pinned to core (-1 is no affinity) */
        .task_max_sleep_ms = 500,            /* Maximum sleep in LVGL task */
        .timer_period_ms = 20,               /* LVGL timer tick period in ms */
        .task_stack_caps = MALLOC_CAP_SPIRAM // lvgl的任务堆栈放再哪里
    };
    lvgl_port_init(&lvgl_cfg); // 初始化lvgl端口
    // 2.2、添加LCD屏幕
    lvgl_port_display_cfg_t disp_cfg = {
        .io_handle = lcd_io_handle,                      // lcd输入输出端口句柄
        .panel_handle = lcd_panel_handle,                // lcd画板句柄
        .buffer_size = LCD_H_RES * LCD_DRAW_BUFF_HEIGHT, // 屏幕缓冲区大小，字节为单位
        .double_buffer = LCD_DRAW_BUFF_DOUBLE,
        .hres = LCD_V_RES,
        .vres = LCD_H_RES,
        .monochrome = false, // 如果是单色显示器，则需要将此参数置为true
#if LVGL_VERSION_MAJOR >= 9
        .color_format = LV_COLOR_FORMAT_RGB565, // lcd显示模式为rgb565
#endif
        .rotation = {
            .swap_xy = false,
            .mirror_x = true,
            .mirror_y = true,
        },
        .flags = {
            .buff_dma = true,    // 启用dma
            .buff_spiram = true, // 分配的LVGL缓冲区存放在spiram上
#if LVGL_VERSION_MAJOR >= 9
            .swap_bytes = true, // 交换字节的大小端，因为单片机是小端序，spi是高位优先
#endif
            .full_refresh = false, // 关闭每一次绘制都让屏幕重新刷新
        }};
    // 2.3、添加LCD面板
    lvgl_disp = lvgl_port_add_disp(&disp_cfg);

    // 3、创建屏幕对象
    screen = lv_scr_act();

    // 4、创建lvgl所需要的组件
    App_Display_CreateCompent();
}

/**
 * @brief 设置标题显示内容
 *
 * @param datas
 */
void App_Display_SetTitleText(char *datas)
{
    lvgl_port_lock(0);
    lv_label_set_text(title, datas);
    lvgl_port_unlock();
}

/**
 * @brief 设置内容标签显示文字
 *
 * @param datas
 */
void App_Display_SetContentText(char *datas)
{
    lvgl_port_lock(0);
    lv_label_set_text(contentLabel, datas);
    lvgl_port_unlock();
}

/**
 * @brief 设置emoji显示文字
 *
 * @param datas
 */
void App_Display_SetEmojiText(char *emotion)
{
    // 从数组中遍历
    for (uint8_t i = 0; i < sizeof(emojiList) / sizeof(EmojiStruct); i++)
    {
        if (strcmp(emojiList[i].text, emotion) == 0)
        {
            lvgl_port_lock(0);
            lv_label_set_text(emojiLable, emojiList[i].emoji);
            lvgl_port_unlock();
            return;
        }
    }
}

lv_obj_t *qr;
/**
 * @brief 显示二维码
 *
 * @param datas
 * @param len
 */
void App_Display_ShowQRCode(void *datas, size_t len)
{

    lvgl_port_lock(0);
    // 背景色
    lv_color_t bg_color = lv_color_white();
    // 前景色
    lv_color_t fg_color = lv_color_black();

    qr = lv_qrcode_create(screen);
    lv_qrcode_set_size(qr, 200);
    lv_qrcode_set_dark_color(qr, fg_color);
    lv_qrcode_set_light_color(qr, bg_color);

    lv_qrcode_update(qr, datas, len);
    lv_obj_center(qr);

    /*Add a border with bg_color*/
    lv_obj_set_style_border_color(qr, bg_color, 0);
    lv_obj_set_style_border_width(qr, 8, 0);
    lvgl_port_unlock();
}

/**
 * @brief 删除二维码
 *
 */
void App_Display_DeleteQRCode(void)
{
    if (qr)
    {
        lvgl_port_lock(0);
        lv_obj_delete(qr);
        lvgl_port_unlock();
    }
}