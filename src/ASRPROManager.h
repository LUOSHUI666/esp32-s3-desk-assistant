/**
 * ASRPROManager.h —— 离线语音唤醒模块（C 语言风格）
 *
 * ASRPRO 通过 UART 和 ESP32 通信
 * 检测到唤醒词 → 串口发送 "WAKE\n" → ESP32 解析 → 触发回调
 *
 * ASRPRO 需要用天问Block IDE 单独编程：
 *   唤醒词设为"你好小德"，检测到后通过 UART 发送 "WAKE\n"
 */

#ifndef ASRPRO_MANAGER_H
#define ASRPRO_MANAGER_H

#include <Arduino.h>
#include "Config.h"

/* 唤醒回调函数指针类型 */
typedef void (*wakeword_callback_t)(void);

typedef struct {
    HardwareSerial* serial;
    wakeword_callback_t on_wake;
    char buffer[32];
    uint8_t buf_idx;
} ASRPROManager;

void asrpro_init(ASRPROManager* ap) {
    ap->serial = &Serial2;
    /* 115200, 8N1（最通用的串口配置）
       相当于 CubeMX USART 配: 115200, 8bits, None, 1bit */
    ap->serial->begin(ASRPRO_BAUD, SERIAL_8N1, ASRPRO_RX, ASRPRO_TX);
    ap->on_wake = NULL;
    memset(ap->buffer, 0, sizeof(ap->buffer));
    ap->buf_idx = 0;
    Serial.println("[ASRPRO] 已就绪");
}

void asrpro_set_callback(ASRPROManager* ap, wakeword_callback_t cb) {
    ap->on_wake = cb;
}

/**
 * 放在 loop() 里反复调用
 * 检查串口有没有收到数据，解析唤醒词
 */
void asrpro_poll(ASRPROManager* ap) {
    while (ap->serial->available() > 0) {
        char c = ap->serial->read();

        if (c == '\n') {
            /* 收到完整一行 */
            ap->buffer[ap->buf_idx] = '\0';

            if (strcmp(ap->buffer, "WAKE") == 0 && ap->on_wake != NULL) {
                Serial.println("[ASRPRO] 检测到唤醒词！");
                ap->on_wake();  /* 调用用户注册的回调 */
            }

            /* 清缓冲，准备下一行 */
            ap->buf_idx = 0;
            memset(ap->buffer, 0, sizeof(ap->buffer));

        } else if (ap->buf_idx < sizeof(ap->buffer) - 1) {
            ap->buffer[ap->buf_idx++] = c;
        }
    }
}

#endif /* ASRPRO_MANAGER_H */
