#ifndef BUTTON_CONTROL_H
#define BUTTON_CONTROL_H

#include <stdbool.h>
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "led_control.h"
#include "vibration_control.h"

// 启用/禁用按钮功能
#define ENABLE_BUTTON_CONTROL 1  // 1=启用按钮控制，0=禁用按钮控制

// 按钮GPIO定义
#define BUTTON_GPIO           9   // TTP223触摸按钮连接的GPIO
#define BUTTON_ACTIVE_LEVEL   1   // 按钮按下时为高电平

// 按钮事件类型
typedef enum {
    BUTTON_EVENT_SHORT_PRESS = 0,
    BUTTON_EVENT_LONG_PRESS,
    BUTTON_EVENT_DOUBLE_PRESS
} button_event_type_t;

// 按钮事件结构体
typedef struct {
    button_event_type_t type;
    int64_t timestamp;
} button_event_t;

// 按钮事件队列
extern QueueHandle_t button_event_queue;

// 按钮定时器
#define BUTTON_DEBOUNCE_MS      20               // 防抖时间 (ms)
#define DOUBLE_CLICK_TIMEOUT_MS 300              // 双击超时时间 (ms)
#define LONG_PRESS_TIMEOUT_MS   400              // 长按超时时间 (ms)
#define LONG_PRESS_INTERVAL_MS  500              // 长按重复间隔 (ms)

// 函数声明
void button_init(void);
void button_task(void *pvParameters);
QueueHandle_t button_get_event_queue(void);
void button_event_handler(button_event_t event);

#endif // BUTTON_CONTROL_H 