/**
 * DisplayManager.h —— 屏幕显示管理（Phase 1 简化版）
 *
 * 当前版本：用串口输出代替屏幕显示
 * 后续接线 ST7735 屏幕后，替换为 TFT_eSPI 版本
 */

#ifndef DISPLAY_MANAGER_H
#define DISPLAY_MANAGER_H

#include <Arduino.h>

typedef struct {
    int dummy;  /* 占位，后续接屏幕时会用到 */
} DisplayManager;

void display_init(DisplayManager* dm) {
    (void)dm;  /* 未使用参数 */
    Serial.println("[显示] 当前模式：串口输出（屏幕待接线）");
}

void display_show_idle(DisplayManager* dm) {
    (void)dm;
    Serial.println("[UI] 待机——等待'你好小德'");
}

void display_show_listening(DisplayManager* dm) {
    (void)dm;
    Serial.println("[UI] 正在聆听...");
}

void display_show_thinking(DisplayManager* dm) {
    (void)dm;
    Serial.println("[UI] 思考中...");
}

void display_show_speaking(DisplayManager* dm, const char* text) {
    (void)dm;
    Serial.printf("[UI] 小德: %s\n", text ? text : "");
}

void display_show_error(DisplayManager* dm, const char* msg) {
    (void)dm;
    Serial.printf("[UI] 错误: %s\n", msg ? msg : "未知");
}

#endif /* DISPLAY_MANAGER_H */
