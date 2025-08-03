#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "led_control.h"

static const char *TAG = "LED_CONTROL";

// LED状态变量
static led_state_t current_led_state = LED_OFF;
static bool led_blink_running = false;
static bool led_breath_running = false;

// 初始化LED控制
void led_init(void)
{
#if ENABLE_LED_CONTROL
    ESP_LOGI(TAG, "Initializing LED control...");
    
    // 配置LED PWM
    ledc_timer_config_t ledc_timer = {
        .duty_resolution = LEDC_DUTY_RES,
        .freq_hz = LEDC_FREQUENCY,
        .speed_mode = LEDC_MODE,
        .timer_num = LEDC_TIMER,
        .clk_cfg = LEDC_AUTO_CLK
    };
    ESP_ERROR_CHECK(ledc_timer_config(&ledc_timer));
    
    // 配置LED通道
    ledc_channel_config_t ledc_channel = {
        .channel = LEDC_CHANNEL,
        .duty = 0,
        .gpio_num = LEDC_OUTPUT_IO,
        .speed_mode = LEDC_MODE,
        .hpoint = 0,
        .timer_sel = LEDC_TIMER
    };
    ESP_ERROR_CHECK(ledc_channel_config(&ledc_channel));
    
    // 初始状态：LED关闭
    led_set_state(LED_OFF);
    
    ESP_LOGI(TAG, "LED control initialized on GPIO %d", LEDC_OUTPUT_IO);
#else
    ESP_LOGI(TAG, "LED control disabled");
#endif
}

// 设置LED状态
void led_set_state(led_state_t state)
{
#if ENABLE_LED_CONTROL
    current_led_state = state;
    
    switch (state) {
        case LED_OFF:
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            led_blink_running = false;
            led_breath_running = false;
            break;
            
        case LED_ON:
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, LEDC_MAX_DUTY);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            led_blink_running = false;
            led_breath_running = false;
            break;
            
        case LED_BLINK:
            led_blink_running = true;
            led_breath_running = false;
            break;
            
        case LED_BREATH:
            led_blink_running = false;
            led_breath_running = true;
            break;
    }
    
    ESP_LOGI(TAG, "LED state set to: %d", state);
#endif
}

// 获取当前LED状态
led_state_t led_get_state(void)
{
    return current_led_state;
}

// LED闪烁任务
void led_blink_task(void *pvParameters)
{
#if ENABLE_LED_CONTROL
    while (1) {
        if (led_blink_running) {
            // 闪烁效果
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, LEDC_MAX_DUTY);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            vTaskDelay(BLINK_INTERVAL_MS / portTICK_PERIOD_MS);
            
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, 0);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            vTaskDelay(BLINK_INTERVAL_MS / portTICK_PERIOD_MS);
        } else {
            vTaskDelay(100 / portTICK_PERIOD_MS);
        }
    }
#else
    // 如果LED控制被禁用，任务直接退出
    vTaskDelete(NULL);
#endif
}

// LED呼吸灯任务
void led_breath_task(void *pvParameters)
{
#if ENABLE_LED_CONTROL
    uint32_t brightness = 0;
    int32_t direction = BREATH_STEP;
    
    while (1) {
        if (led_breath_running) {
            // 呼吸效果
            brightness += direction;
            if (brightness >= LEDC_MAX_DUTY) {
                direction = -BREATH_STEP;
            } else if (brightness <= 0) {
                direction = BREATH_STEP;
            }
            
            ledc_set_duty(LEDC_MODE, LEDC_CHANNEL, brightness);
            ledc_update_duty(LEDC_MODE, LEDC_CHANNEL);
            vTaskDelay(BREATH_INTERVAL_MS / portTICK_PERIOD_MS);
        } else {
            vTaskDelay(100 / portTICK_PERIOD_MS);
        }
    }
#else
    // 如果LED控制被禁用，任务直接退出
    vTaskDelete(NULL);
#endif
} 