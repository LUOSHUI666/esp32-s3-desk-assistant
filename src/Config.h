/**
 * Config.h —— 全局配置参数
 *
 * 这个文件相当于 CubeMX 的 .ioc + main.h 里的 #define 常量
 * 所有外设引脚、WiFi 密码、服务器地址都在这里定义
 * 需要修改配置时只需要改这一个文件
 */

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

/* ========== WiFi 配置 ========== */
/* 改成你自己的 WiFi 名和密码 */
#define WIFI_SSID     "你的WiFi名字"
#define WIFI_PASSWORD "你的WiFi密码"

/* ========== 服务器配置 ========== */
/* 后端 Python 跑在电脑上，改成你电脑的 IP 地址
   在电脑上用 ipconfig 查看 */
#define WS_HOST "192.168.1.100"
#define WS_PORT 8765

/* ========== I2S 音频引脚 ========== */
/* INMP441 麦克风（输入）和 MAX98357 功放（输出）共享 BCLK 和 LRCLK */
#define I2S_BCLK   17   /* 位时钟（INMP441 SCK = MAX98357 BCLK） */
#define I2S_LRCLK   7   /* 左右声道选择（INMP441 WS = MAX98357 LRC） */
#define I2S_DIN     8   /* 数据输入：INMP441 SD → ESP32 GPIO 8 */
#define I2S_DOUT    4   /* 数据输出：ESP32 GPIO 4 → MAX98357 DIN */
#define AMP_SD      5   /* MAX98357 使能引脚（高电平=工作） */

/* ========== ASRPRO 串口 ========== */
#define ASRPRO_RX   19   /* ESP32 接收 ASRPRO 发来的数据（接 ASRPRO TX） */
#define ASRPRO_TX   18   /* ESP32 发给 ASRPRO（接 ASRPRO RX） */
#define ASRPRO_BAUD 115200

/* ========== 显示屏 ST7735 SPI ========== */
#define TFT_MOSI    11
#define TFT_SCLK    12
#define TFT_CS      14
#define TFT_DC      10
#define TFT_RST      9
#define TFT_BL      13

/* ========== 板载按钮 ========== */
#define BTN_BOOT     0   /* BOOT 键，低电平触发 */
/* LED_BUILTIN 在 pins_arduino.h 中已定义，这里不需要重复 */

/* ========== 音频参数 ========== */
#define SAMPLE_RATE_IN   16000   /* 麦克风采样率 */
#define SAMPLE_RATE_OUT  24000   /* 喇叭播放采样率 */
#define FRAME_MS         60      /* 每帧时长（毫秒） */
/* 每帧采样数 = 16000 * 0.06 = 960 */
#define FRAME_SAMPLES_IN  (SAMPLE_RATE_IN * FRAME_MS / 1000)
#define FRAME_SAMPLES_OUT (SAMPLE_RATE_OUT * FRAME_MS / 1000)

/* ========== 自动停止录音 ========== */
#define SILENCE_THRESHOLD_COUNT 33   /* 连续 33 帧（≈2秒）没声音就停止 */
#define SILENCE_RMS_LEVEL       300  /* RMS 音量 < 300 视为静音 */

#endif /* CONFIG_H */
