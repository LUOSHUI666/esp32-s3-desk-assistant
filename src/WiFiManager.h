/**
 * WiFiManager.h —— WiFi 连接管理（C 语言风格）
 *
 * 用 struct 封装状态，函数第一个参数是指向 struct 的指针
 *
 * 用法：
 *   WiFiManager wifi;
 *   wifi_manager_init(&wifi);
 *   if (wifi_manager_wait_connect(&wifi, 15000)) {
 *       // 已连接！
 *   }
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include "Config.h"

typedef struct {
    bool connected;
    unsigned long last_check_ms;
} WiFiManager;

/**
 * 初始化 WiFi 并开始连接
 * 相当于 CubeMX 的 MX_WiFi_Init() + HAL_WiFi_Connect()
 */
void wifi_manager_init(WiFiManager* wm) {
    wm->connected = false;
    wm->last_check_ms = 0;

    WiFi.mode(WIFI_STA);                    /* Station 模式：连路由器 */
    WiFi.setHostname("desk-assistant");     /* 路由器里看到的名字 */
    WiFi.begin(WIFI_SSID, WIFI_PASSWORD);   /* 开始连接 */
    Serial.print("[WiFi] 正在连接 ");
    Serial.print(WIFI_SSID);
}

/**
 * 等待连接成功（阻塞式，最多等 timeout_ms 毫秒）
 * 返回 true = 连接成功，false = 超时
 *
 * 相当于 HAL_WiFi_Connect() 的阻塞版本
 */
bool wifi_manager_wait_connect(WiFiManager* wm, unsigned long timeout_ms) {
    unsigned long start = millis();
    while (WiFi.status() != WL_CONNECTED) {
        if (millis() - start > timeout_ms) {
            Serial.println("\n[WiFi] 连接超时！检查 SSID 和密码。");
            wm->connected = false;
            return false;
        }
        delay(500);
        Serial.print(".");
    }
    wm->connected = true;
    Serial.println("\n[WiFi] 连接成功！");
    Serial.print("[WiFi] IP 地址: ");
    Serial.println(WiFi.localIP());
    return true;
}

/**
 * 非阻塞检查：WiFi 还在线吗？
 * 放在 loop() 里定期调用
 */
bool wifi_manager_is_connected(WiFiManager* wm) {
    wl_status_t status = WiFi.status();
    wm->connected = (status == WL_CONNECTED);
    return wm->connected;
}

#endif /* WIFI_MANAGER_H */
