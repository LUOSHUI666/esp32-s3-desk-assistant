/**
 * main.cpp —— 桌面智能助手 主程序（Phase 1 版本）
 *
 * 当前功能：
 *   - WiFi 连接
 *   - WebSocket 通信（JSON 控制消息）
 *   - I2S 音频录音和播放（PCM 直传，无 Opus 压缩）
 *   - 状态机：IDLE → LISTENING → PROCESSING → SPEAKING → IDLE
 *
 * 后续添加：
 *   - Opus 音频编解码（节省带宽）
 *   - ST7735 屏幕显示
 *   - ASRPRO 唤醒词检测
 */

#include <Arduino.h>
#include <math.h>
#include "Config.h"
#include "WiFiManager.h"
#include "WebSocketClient.h"
#include "AudioManager.h"
#include "DisplayManager.h"

/* ====== 应用状态 ====== */
typedef enum {
    STATE_IDLE,
    STATE_LISTENING,
    STATE_PROCESSING,
    STATE_SPEAKING,
    STATE_ERROR
} AppState;

/* ====== 全局对象 ====== */
static WiFiManager     wifi_mgr;
static WebSocketClient ws_client;
static AudioManager    audio_mgr;
static DisplayManager  display_mgr;

static AppState g_state = STATE_IDLE;
static int      g_silence_count = 0;

/* ====== 前向声明 ====== */
static void on_json_message(JsonDocument* doc);
static void on_audio_data(const uint8_t* data, size_t len);
static void capture_and_send_frame(void);
static void check_silence(const int16_t* pcm, int samples);

/* ================================================================
   setup() —— 上电初始化
   ================================================================ */
void setup() {
    Serial.begin(115200);
    delay(1000);
    Serial.println("\n===== 桌面智能助手 v0.1 =====");

    /* 1. 显示 */
    display_init(&display_mgr);

    /* 2. WiFi */
    wifi_manager_init(&wifi_mgr);
    if (!wifi_manager_wait_connect(&wifi_mgr, 15000)) {
        display_show_error(&display_mgr, "WiFi连接失败");
        delay(3000);
        ESP.restart();
    }

    /* 3. 音频（先只初始化播放，测试通过后再加录音）
       如果还没接 MAX98357，注释掉下面两行即可跳过音频 */
    if (!audio_init_playback(&audio_mgr)) {
        Serial.println("[警告] 音频播放初始化失败，继续运行");
    }
    /* 录音暂时不初始化（等 INMP441 接线后再启用） */
    /* audio_init_capture(&audio_mgr); */

    /* 4. WebSocket */
    ws_client_init(&ws_client);
    ws_client_on_json(&ws_client, on_json_message);
    ws_client_on_audio(&ws_client, on_audio_data);
    ws_client_begin(&ws_client);

    /* 5. BOOT 按钮（按下触发录音/停止） */
    pinMode(BTN_BOOT, INPUT_PULLUP);

    display_show_idle(&display_mgr);
    Serial.println("===== 就绪 =====");
}

/* ================================================================
   loop() —— 主循环
   ================================================================ */
void loop() {
    ws_client_poll(&ws_client);

    /* BOOT 按钮 */
    static unsigned long last_btn = 0;
    if (millis() - last_btn > 100) {
        last_btn = millis();
        if (digitalRead(BTN_BOOT) == LOW) {
            delay(30);
            if (digitalRead(BTN_BOOT) == LOW) {
                if (g_state == STATE_IDLE) {
                    /* 开始录音 */
                    g_state = STATE_LISTENING;
                    g_silence_count = 0;
                    display_show_listening(&display_mgr);

                    JsonDocument doc;
                    doc["type"] = "listen";
                    doc["state"] = "start";
                    ws_client_send_json(&ws_client, &doc);
                }
                else if (g_state == STATE_LISTENING) {
                    /* 手动停止 */
                    JsonDocument doc;
                    doc["type"] = "listen";
                    doc["state"] = "stop";
                    ws_client_send_json(&ws_client, &doc);
                    g_state = STATE_PROCESSING;
                    display_show_thinking(&display_mgr);
                }
            }
        }
    }

    /* 状态机 */
    switch (g_state) {
        case STATE_LISTENING: {
            static unsigned long last_frame = 0;
            if (millis() - last_frame >= FRAME_MS) {
                last_frame = millis();
                capture_and_send_frame();
            }
            break;
        }
        case STATE_ERROR: {
            static unsigned long last_reconnect = 0;
            if (millis() - last_reconnect > 10000) {
                last_reconnect = millis();
                if (!ws_client_is_connected(&ws_client)) {
                    ws_client_begin(&ws_client);
                }
                if (ws_client_is_connected(&ws_client)) {
                    g_state = STATE_IDLE;
                    display_show_idle(&display_mgr);
                }
            }
            break;
        }
        default:
            break;
    }

    /* WiFi 断开检测 */
    if (!wifi_manager_is_connected(&wifi_mgr)) {
        if (g_state != STATE_ERROR) {
            g_state = STATE_ERROR;
            display_show_error(&display_mgr, "WiFi断开");
        }
    }
}

/* ================================================================
   回调函数
   ================================================================ */

static void on_json_message(JsonDocument* doc) {
    const char* type = (*doc)["type"];
    Serial.printf("[收到JSON] type=%s\n", type ? type : "null");

    if (strcmp(type, "hello") == 0) {
        const char* sid = (*doc)["session_id"];
        Serial.printf("[WS] 握手成功，会话: %s\n", sid ? sid : "?");
    }
    else if (strcmp(type, "stt") == 0) {
        const char* text = (*doc)["text"];
        Serial.printf("[识别] %s\n", text ? text : "");
    }
    else if (strcmp(type, "llm") == 0) {
        const char* text = (*doc)["text"];
        display_show_speaking(&display_mgr, text ? text : "");
    }
    else if (strcmp(type, "tts") == 0) {
        const char* tts_state = (*doc)["state"];
        if (tts_state && strcmp(tts_state, "start") == 0) {
            g_state = STATE_SPEAKING;
            Serial.println("[TTS] 开始播放");
        } else if (tts_state && strcmp(tts_state, "stop") == 0) {
            g_state = STATE_IDLE;
            display_show_idle(&display_mgr);
            Serial.println("[TTS] 播放完毕");
        }
    }
    else if (strcmp(type, "error") == 0) {
        const char* msg = (*doc)["message"];
        display_show_error(&display_mgr, msg ? msg : "未知错误");
        delay(2000);
        g_state = STATE_IDLE;
        display_show_idle(&display_mgr);
    }
}

static void on_audio_data(const uint8_t* data, size_t len) {
    /* Phase 2: 接收 Opus 音频 → 解码 → 播放
       当前版本：收到原始 PCM 16bit 数据直接播放 */
    if (g_state != STATE_SPEAKING) return;

    int16_t* pcm = (int16_t*)data;
    size_t samples = len / 2;  /* 16bit = 2 bytes/sample */
    if (samples > 0) {
        audio_play_pcm(&audio_mgr, pcm, samples);
    }
}

static void capture_and_send_frame(void) {
    /* Phase 2: 录音 → Opus 编码 → 发送
       当前版本：发送空数据占位（等 INMP441 接线后启用） */
    #if 0  /* 等 INMP441 接线后改为 1 */
    int16_t pcm[FRAME_SAMPLES_IN];
    audio_capture_pcm(&audio_mgr, pcm, FRAME_SAMPLES_IN);
    check_silence(pcm, FRAME_SAMPLES_IN);

    /* 直接发送 PCM（临时方案，正式版会用 Opus 压缩） */
    ws_client_send_audio(&ws_client, (const uint8_t*)pcm,
                         FRAME_SAMPLES_IN * sizeof(int16_t));
    #else
    /* 占位：发一帧静音 */
    static int16_t silence[FRAME_SAMPLES_IN] = {0};
    ws_client_send_audio(&ws_client, (const uint8_t*)silence,
                         FRAME_SAMPLES_IN * sizeof(int16_t));
    #endif
}

static void check_silence(const int16_t* pcm, int samples) {
    float sum = 0.0f;
    for (int i = 0; i < samples; i++) {
        sum += (float)pcm[i] * (float)pcm[i];
    }
    float rms = sqrtf(sum / (float)samples);

    if (rms < (float)SILENCE_RMS_LEVEL) {
        g_silence_count++;
        if (g_silence_count >= SILENCE_THRESHOLD_COUNT) {
            JsonDocument doc;
            doc["type"] = "listen";
            doc["state"] = "stop";
            ws_client_send_json(&ws_client, &doc);
            g_state = STATE_PROCESSING;
            display_show_thinking(&display_mgr);
            g_silence_count = 0;
        }
    } else {
        g_silence_count = 0;
    }
}
