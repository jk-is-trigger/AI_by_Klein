#ifndef __INF_LCD_H__
#define __INF_LCD_H__

#include "stdint.h"

#include "esp_lcd_panel_io.h"
#include "esp_lcd_panel_vendor.h"
#include "esp_lcd_panel_ops.h"
#include "driver/gpio.h"
#include "driver/spi_master.h"

// Using SPI2 in the example
#define LCD_SPI_HOST SPI2_HOST

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//////////////////// Please update the following configuration according to your LCD spec //////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#define LCD_PIXEL_CLOCK_HZ (20 * 1000 * 1000)
#define LCD_BK_LIGHT_ON_LEVEL 1
#define LCD_BK_LIGHT_OFF_LEVEL (!LCD_BK_LIGHT_ON_LEVEL)
#define PIN_NUM_SCLK 47
#define PIN_NUM_MOSI 48
#define PIN_NUM_MISO 18
#define PIN_NUM_LCD_DC 45
#define PIN_NUM_LCD_RST 16
#define PIN_NUM_LCD_CS 21
#define PIN_NUM_BK_LIGHT 40
#define PIN_NUM_TOUCH_CS 15

// The pixel number in horizontal and vertical
#define LCD_H_RES 320
#define LCD_V_RES 240

// Bit number used to represent command and parameter
#define LCD_CMD_BITS 8
#define LCD_PARAM_BITS 8

// lcd的一次最大传输行数
#define ONE_TRANSMIT_MAX_LINE_NUM 20.

// LCD面板的句柄
extern esp_lcd_panel_handle_t lcd_panel_handle;
// LCD面板输入输出句柄
extern esp_lcd_panel_io_handle_t lcd_io_handle;

/**
 * @brief 初始化LCD
 *
 */
void Inf_LCD_Init(void);

/**
 * @brief 打开LCD显示屏幕
 *
 */
void Inf_LCD_ONLCD(void);

/**
 * @brief 关闭LCD显示屏幕
 *
 */
void Inf_LCD_OFFLCD(void);

#endif /* __INF_LCD_H__ */