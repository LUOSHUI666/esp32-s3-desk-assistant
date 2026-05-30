/**
 * User_Setup.h —— TFT_eSPI 库的配置文件
 *
 * 告诉 TFT_eSPI 库：你用的什么屏幕、接的什么引脚
 * 放在 include/ 目录，库编译时会自动找到
 *
 * 你的屏幕：1.8" 128x160 RGB TFT，ST7735 控制器
 */

#ifndef USER_SETUP_H
#define USER_SETUP_H

/* 驱动芯片型号 */
#define ST7735_DRIVER

/* 屏幕分辨率 */
#define TFT_WIDTH  128
#define TFT_HEIGHT 160

/* ST7735 子型号
   Green Tab 是最常见的 128x160 版本
   如果颜色不对，试试 ST7735_REDTAB 或 ST7735_BLACKTAB */
#define ST7735_GREENTAB

/* 颜色反转（ST7735 通常需要反转） */
#define TFT_INVERSION_ON

/* SPI 引脚定义 */
#define TFT_MOSI  11
#define TFT_SCLK  12
#define TFT_CS    14
#define TFT_DC    10
#define TFT_RST    9

/* 背光引脚 */
#define TFT_BL    13
#define TFT_BACKLIGHT_ON  HIGH

/* SPI 频率 (Hz) */
#define SPI_FREQUENCY        27000000
#define SPI_READ_FREQUENCY   20000000

/* 字体（可选，注释掉不需要的可以节省 Flash） */
#define LOAD_GLCD   // 字体 1：原始 Adafruit 5x7 像素
#define LOAD_FONT2  // 字体 2：小号 8 像素
// #define LOAD_FONT4  // 字体 4：中号 26 像素
// #define LOAD_FONT6  // 字体 6：大号 48 像素
// #define LOAD_FONT7  // 字体 7：7 段数码管
// #define LOAD_FONT8  // 字体 8：大号 75 像素
// #define LOAD_GFXFF  // FreeFonts（需要包含 GFXFF 目录）

// #define SMOOTH_FONT  // 平滑字体（会增大 Flash 占用）

/* 其他优化 */
// #define SPI_TOUCH_FREQUENCY  2500000

#endif /* USER_SETUP_H */
