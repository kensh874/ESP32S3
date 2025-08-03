#ifndef LED_CONTROL_H
#define LED_CONTROL_H

#include "driver/gpio.h"
#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// 启用/禁用LED功能
#define ENABLE_LED_CONTROL 1  // 1=启用LED控制，0=禁用LED控制

// LED GPIO定义
#define LED_GPIO          2   // LED连接的GPIO

// LED状态定义
typedef enum {
    LED_OFF,     // 关闭
    LED_ON,      // 常亮
    LED_BLINK,   // 闪烁
    LED_BREATH   // 呼吸
} led_state_t;

// LEDC 配置
#define LEDC_TIMER              LEDC_TIMER_0
#define LEDC_MODE               LEDC_LOW_SPEED_MODE
#define LEDC_OUTPUT_IO          4   // LED连接的GPIO
#define LEDC_CHANNEL            LEDC_CHANNEL_0
#define LEDC_DUTY_RES           LEDC_TIMER_13_BIT // 分辨率 (2^13 = 8192)
#define LEDC_FREQUENCY          5000              // 频率 (Hz)
#define LEDC_MAX_DUTY           8191              // 最大占空比 (2^13 - 1)

// 呼吸灯参数
#define BREATH_STEP             40               // 呼吸步进
#define BREATH_INTERVAL_MS      8                // 呼吸间隔 (ms)

// 闪烁参数
#define BLINK_INTERVAL_MS       300              // 闪烁间隔 (ms)

// 函数声明
void led_init(void);
void led_set_state(led_state_t state);
led_state_t led_get_state(void);
void led_blink_task(void *pvParameters);
void led_breath_task(void *pvParameters);

#endif // LED_CONTROL_H 