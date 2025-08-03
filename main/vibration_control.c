#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/portmacro.h"
#include "vibration_control.h"

static const char *TAG = "VIBRATION_CONTROL";

// 全局变量
static bool vibration_in_progress = false;

// 初始化震动模块
void vibration_init(void)
{
#if ENABLE_VIBRATION
    gpio_config_t vib_gpio_conf = {
        .intr_type    = GPIO_INTR_DISABLE,
        .mode         = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << VIBRATION_GPIO),
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .pull_up_en   = GPIO_PULLUP_DISABLE
    };
    gpio_config(&vib_gpio_conf);
    gpio_set_level(VIBRATION_GPIO, 0); // 初始状态为关闭
    ESP_LOGI(TAG, "Vibration motor initialized on GPIO %d", VIBRATION_GPIO);
#else
    ESP_LOGI(TAG, "Vibration motor disabled");
#endif
}

// 开始震动
void vibration_start(void)
{
#if ENABLE_VIBRATION
    gpio_set_level(VIBRATION_GPIO, 1);
    vibration_in_progress = true;
    ESP_LOGI(TAG, "Vibration: ON");
#endif
}

// 停止震动
void vibration_stop(void)
{
#if ENABLE_VIBRATION
    gpio_set_level(VIBRATION_GPIO, 0);
    vibration_in_progress = false;
    ESP_LOGI(TAG, "Vibration: OFF");
#endif
}

// 测试震动
void vibration_test(void)
{
#if ENABLE_VIBRATION
    ESP_LOGI(TAG, "*** VIBRATION TEST: Startup ***");
    vibration_start();
    vTaskDelay(300 / portTICK_PERIOD_MS);
    vibration_stop();
#endif
} 