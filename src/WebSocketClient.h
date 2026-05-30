/**
 * WebSocketClient.h —— WebSocket 客户端（C 语言风格）
 *
 * 用函数指针实现回调机制，不依赖 C++ std::function
 *
 * 用法：
 *   WebSocketClient ws;
 *   ws_client_init(&ws);
 *   ws_client_on_json(&ws, my_json_handler);    // 注册回调
 *   ws_client_on_audio(&ws, my_audio_handler);  // 注册回调
 *   // 在 loop() 里：ws_client_poll(&ws);
 */

#ifndef WEBSOCKET_CLIENT_H
#define WEBSOCKET_CLIENT_H

#include <WebSocketsClient.h>
#include <ArduinoJson.h>
#include "Config.h"

/* 函数指针类型：收到 JSON 消息时调用 */
typedef void (*json_callback_t)(JsonDocument* doc);
/* 函数指针类型：收到音频二进制帧时调用 */
typedef void (*audio_callback_t)(const uint8_t* data, size_t len);

typedef struct {
    WebSocketsClient ws;           /* 底层库对象 */
    json_callback_t on_json;       /* 用户注册的 JSON 回调 */
    audio_callback_t on_audio;     /* 用户注册的音频回调 */
    unsigned long last_ping_ms;    /* 上次心跳时间 */
    bool connected;
    char host[64];
    uint16_t port;
} WebSocketClient;

/* 前向声明：内部事件处理函数 */
static void ws_internal_handle_event(WebSocketClient* client, WStype_t type,
                                     uint8_t* payload, size_t length);

/* ==================================================================
   公开 API
   ================================================================== */

/**
 * 初始化 WebSocket 客户端
 */
void ws_client_init(WebSocketClient* client) {
    client->on_json = NULL;
    client->on_audio = NULL;
    client->connected = false;
    client->last_ping_ms = 0;
    strncpy(client->host, WS_HOST, sizeof(client->host) - 1);
    client->port = WS_PORT;

    /* 设置底层库的事件回调（这里用 lambda 适配 C++ 库到 C 风格） */
    client->ws.onEvent([client](WStype_t type, uint8_t* payload, size_t length) {
        ws_internal_handle_event(client, type, payload, length);
    });
}

/**
 * 开始连接服务器
 */
void ws_client_begin(WebSocketClient* client) {
    char path[32];
    snprintf(path, sizeof(path), "/");
    client->ws.begin(client->host, client->port, path);
    client->ws.setReconnectInterval(1000);  /* 断线后自动重连，起始间隔 1 秒 */
}

/**
 * 必须在 loop() 里反复调用，处理网络收发
 */
void ws_client_poll(WebSocketClient* client) {
    client->ws.loop();

    /* 心跳：每 30 秒发一次 ping */
    if (client->connected && millis() - client->last_ping_ms > 30000) {
        client->last_ping_ms = millis();
        client->ws.sendPing();
    }
}

/**
 * 注册 JSON 消息回调
 */
void ws_client_on_json(WebSocketClient* client, json_callback_t callback) {
    client->on_json = callback;
}

/**
 * 注册音频消息回调
 */
void ws_client_on_audio(WebSocketClient* client, audio_callback_t callback) {
    client->on_audio = callback;
}

/**
 * 发送 JSON 消息
 */
void ws_client_send_json(WebSocketClient* client, JsonDocument* doc) {
    String json_str;
    serializeJson(*doc, json_str);
    client->ws.sendTXT(json_str);
}

/**
 * 发送 Opus 音频二进制帧
 * 格式：[1byte type=0][1byte reserved][2bytes len BE][N bytes opus_data]
 */
void ws_client_send_audio(WebSocketClient* client,
                          const uint8_t* opus_data, size_t opus_len) {
    /* 构建 4 字节头部 */
    uint8_t header[4];
    header[0] = 0x00;  /* 类型：0 = Opus 音频 */
    header[1] = 0x00;  /* 保留 */
    header[2] = (opus_len >> 8) & 0xFF;   /* 长度高字节（大端序） */
    header[3] = opus_len & 0xFF;          /* 长度低字节 */

    /* 发送头部 */
    client->ws.sendBIN(header, 4);
    /* 发送 Opus 数据 */
    if (opus_len > 0) {
        client->ws.sendBIN(opus_data, opus_len);
    }
}

bool ws_client_is_connected(WebSocketClient* client) {
    return client->connected;
}

/* ==================================================================
   内部实现
   ================================================================== */

static void ws_send_hello(WebSocketClient* client) {
    JsonDocument doc;
    doc["type"] = "hello";
    doc["version"] = 1;
    doc["transport"] = "websocket";

    JsonObject audio = doc["audio_params"].to<JsonObject>();
    audio["format"] = "opus";
    audio["sample_rate"] = 16000;
    audio["channels"] = 1;
    audio["frame_duration"] = 60;

    ws_client_send_json(client, &doc);
}

static void ws_internal_handle_event(WebSocketClient* client, WStype_t type,
                                     uint8_t* payload, size_t length) {
    switch (type) {
        case WStype_CONNECTED:
            Serial.println("[WS] 已连接到服务器");
            client->connected = true;
            ws_send_hello(client);  /* 握手 */
            break;

        case WStype_DISCONNECTED:
            Serial.println("[WS] 连接断开，将自动重连...");
            client->connected = false;
            break;

        case WStype_TEXT:
            /* 收到 JSON 文本帧 */
            if (client->on_json != NULL && payload != NULL) {
                JsonDocument doc;
                DeserializationError err = deserializeJson(doc, payload, length);
                if (!err) {
                    client->on_json(&doc);
                }
            }
            break;

        case WStype_BIN:
            /* 收到二进制音频帧：跳过 4 字节头部，剩余是 Opus 数据 */
            if (client->on_audio != NULL && payload != NULL && length > 4) {
                client->on_audio(payload + 4, length - 4);
            }
            break;

        case WStype_PING:
        case WStype_PONG:
            /* 心跳包，什么都不用做 */
            break;
    }
}

#endif /* WEBSOCKET_CLIENT_H */
