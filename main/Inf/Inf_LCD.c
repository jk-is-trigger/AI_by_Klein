#include "Inf_LCD.h"
#include "Common_Debug.h"
#include "Common_Config.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// LCD面板的句柄
esp_lcd_panel_handle_t lcd_panel_handle = NULL;
// LCD面板输入输出句柄
esp_lcd_panel_io_handle_t lcd_io_handle = NULL;

/**
 * @brief 初始化LCD
 *
 */
void Inf_LCD_Init(void)
{
    // 1、初始化LCD背光面板的引脚
    gpio_config_t bk_gpio_config = {
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = 1ULL << PIN_NUM_BK_LIGHT};
    ESP_ERROR_CHECK(gpio_config(&bk_gpio_config));

    // 2、初始化SPI通讯
    spi_bus_config_t buscfg = {
        .sclk_io_num = PIN_NUM_SCLK,
        .mosi_io_num = PIN_NUM_MOSI,
        .miso_io_num = PIN_NUM_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = LCD_H_RES * ONE_TRANSMIT_MAX_LINE_NUM * sizeof(uint16_t), // spi一次传输的最大行数
    };
    ESP_ERROR_CHECK(spi_bus_initialize(LCD_SPI_HOST, &buscfg, SPI_DMA_CH_AUTO));

    // 3、安装LCD面板的输入输出接口
    esp_lcd_panel_io_spi_config_t io_config = {
        .dc_gpio_num = PIN_NUM_LCD_DC,
        .cs_gpio_num = PIN_NUM_LCD_CS,
        .pclk_hz = LCD_PIXEL_CLOCK_HZ,
        .lcd_cmd_bits = LCD_CMD_BITS,
        .lcd_param_bits = LCD_PARAM_BITS,
        .spi_mode = 0,
        .trans_queue_depth = 10,
    };
    // 3.1、将液晶LCD连接到SPI上
    ESP_ERROR_CHECK(esp_lcd_new_panel_io_spi((esp_lcd_spi_bus_handle_t)LCD_SPI_HOST, &io_config, &lcd_io_handle));

    // 4、配置LCD面板的信息
    esp_lcd_panel_dev_config_t panel_config = {
        .reset_gpio_num = PIN_NUM_LCD_RST,
        .rgb_ele_order = LCD_RGB_ELEMENT_ORDER_RGB, // rgb颜色排列顺序
        .bits_per_pixel = 16,                       // rgb颜色总位数，rgb565，即red5个bit，green6个bit，blue5个bit
    };
    // 4.1、安装st7789芯片驱动
    ESP_ERROR_CHECK(esp_lcd_new_panel_st7789(lcd_io_handle, &panel_config, &lcd_panel_handle));
    // 4.2、复位及初始化LCD
    ESP_ERROR_CHECK(esp_lcd_panel_reset(lcd_panel_handle));
    ESP_ERROR_CHECK(esp_lcd_panel_init(lcd_panel_handle));
    // 4.3、打开屏幕显示
    // ESP_ERROR_CHECK(esp_lcd_panel_swap_xy(lcd_panel_handle, false));       // 是否交换x轴和y轴
    // ESP_ERROR_CHECK(esp_lcd_panel_mirror(lcd_panel_handle, true, true)); // 将屏幕进行旋转
    ESP_ERROR_CHECK(esp_lcd_panel_disp_on_off(lcd_panel_handle, true));
    // 4.4、开启屏幕LCD的背光板
    Inf_LCD_ONLCD();
}

/**
 * @brief 打开LCD显示屏幕
 *
 */
void Inf_LCD_ONLCD(void)
{
    gpio_set_level(PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_ON_LEVEL);
}

/**
 * @brief 关闭LCD显示屏幕
 *
 */
void Inf_LCD_OFFLCD(void)
{
    gpio_set_level(PIN_NUM_BK_LIGHT, LCD_BK_LIGHT_OFF_LEVEL);
}
