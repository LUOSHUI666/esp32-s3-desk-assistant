/**
 * AudioManager.h —— I2S 音频管理（C 语言风格）
 *
 * Phase 1 版本：仅 I2S 录音/播放（PCM 直传，无 Opus 压缩）
 * Opus 编解码将在后续添加硬件接线后配置
 */

#ifndef AUDIO_MANAGER_H
#define AUDIO_MANAGER_H

#include <Arduino.h>
#include <driver/i2s.h>
#include "Config.h"

/* I2S 端口分配 */
#define I2S_TX_PORT  I2S_NUM_0   /* 播放用 */
#define I2S_RX_PORT  I2S_NUM_1   /* 录音用（和播放分开，全双工） */

typedef struct {
    i2s_config_t tx_config;
    i2s_config_t rx_config;
    i2s_pin_config_t tx_pin;
    i2s_pin_config_t rx_pin;
} AudioManager;

/* ==================================================================
   初始化 I2S 播放通道（ESP32 → MAX98357 → 喇叭）
   ================================================================== */
bool audio_init_playback(AudioManager* am) {
    i2s_config_t* cfg = &am->tx_config;
    memset(cfg, 0, sizeof(i2s_config_t));

    cfg->mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg->sample_rate = SAMPLE_RATE_OUT;          /* 24000 Hz */
    cfg->bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg->channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
    cfg->communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg->dma_buf_count = 8;
    cfg->dma_buf_len = 256;
    cfg->use_apll = false;

    esp_err_t ret = i2s_driver_install(I2S_TX_PORT, cfg, 0, NULL);
    if (ret != ESP_OK) {
        Serial.printf("[音频] I2S 播放驱动安装失败: %d\n", ret);
        return false;
    }

    i2s_pin_config_t* pin = &am->tx_pin;
    memset(pin, 0, sizeof(i2s_pin_config_t));
    pin->bck_io_num = I2S_BCLK;
    pin->ws_io_num = I2S_LRCLK;
    pin->data_out_num = I2S_DOUT;
    pin->data_in_num = I2S_PIN_NO_CHANGE;
    i2s_set_pin(I2S_TX_PORT, pin);

    /* 使能功放 */
    pinMode(AMP_SD, OUTPUT);
    digitalWrite(AMP_SD, HIGH);

    Serial.println("[音频] I2S 播放通道初始化完成");
    return true;
}

/* ==================================================================
   初始化 I2S 录音通道（INMP441 → ESP32）
   ================================================================== */
bool audio_init_capture(AudioManager* am) {
    i2s_config_t* cfg = &am->rx_config;
    memset(cfg, 0, sizeof(i2s_config_t));

    cfg->mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_RX);
    cfg->sample_rate = SAMPLE_RATE_IN;           /* 16000 Hz */
    cfg->bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg->channel_format = I2S_CHANNEL_FMT_ONLY_LEFT;
    cfg->communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg->dma_buf_count = 4;
    cfg->dma_buf_len = 512;

    esp_err_t ret = i2s_driver_install(I2S_RX_PORT, cfg, 0, NULL);
    if (ret != ESP_OK) {
        Serial.printf("[音频] I2S 录音驱动安装失败: %d\n", ret);
        return false;
    }

    i2s_pin_config_t* pin = &am->rx_pin;
    memset(pin, 0, sizeof(i2s_pin_config_t));
    pin->bck_io_num = I2S_BCLK;
    pin->ws_io_num = I2S_LRCLK;
    pin->data_in_num = I2S_DIN;
    pin->data_out_num = I2S_PIN_NO_CHANGE;
    i2s_set_pin(I2S_RX_PORT, pin);

    Serial.println("[音频] I2S 录音通道初始化完成");
    return true;
}

/* ==================================================================
   播放 PCM 数据到喇叭
   ================================================================== */
void audio_play_pcm(AudioManager* am, const int16_t* pcm_data,
                    size_t sample_count) {
    size_t written;
    for (size_t i = 0; i < sample_count; i++) {
        int16_t stereo[2] = {pcm_data[i], pcm_data[i]};
        i2s_write(I2S_TX_PORT, stereo, sizeof(stereo), &written, portMAX_DELAY);
    }
}

/* ==================================================================
   读取 PCM 数据（从麦克风）
   ================================================================== */
void audio_capture_pcm(AudioManager* am, int16_t* buffer, size_t sample_count) {
    size_t bytes_read;
    for (size_t i = 0; i < sample_count; i++) {
        int16_t stereo[2];
        i2s_read(I2S_RX_PORT, stereo, sizeof(stereo), &bytes_read, portMAX_DELAY);
        buffer[i] = stereo[0];
    }
}

/* ==================================================================
   播放测试音（440Hz 正弦波）
   不需要接任何硬件，仅 ESP32 + MAX98357 + 喇叭即可测试
   ================================================================== */
void audio_play_test_tone(AudioManager* am, int duration_ms) {
    const int sample_rate = SAMPLE_RATE_OUT;
    int total_samples = sample_rate * duration_ms / 1000;

    #define SINE_TABLE_SIZE 256
    int16_t sine_table[SINE_TABLE_SIZE];
    for (int i = 0; i < SINE_TABLE_SIZE; i++) {
        sine_table[i] = (int16_t)(sin(2.0 * PI * i / SINE_TABLE_SIZE) * 3000);
    }

    Serial.printf("[音频] 播放 440Hz 测试音 %dms\n", duration_ms);

    int table_idx = 0;
    size_t written;
    for (int i = 0; i < total_samples; i++) {
        int16_t stereo[2] = {sine_table[table_idx], sine_table[table_idx]};
        i2s_write(I2S_TX_PORT, stereo, sizeof(stereo), &written, portMAX_DELAY);
        table_idx = (table_idx + 1) % SINE_TABLE_SIZE;
    }

    Serial.println("[音频] 播放完毕");
}

#endif /* AUDIO_MANAGER_H */
