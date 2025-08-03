#include <stdio.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "button_control.h"
#include "vibration_control.h"

static const char *TAG = "BUTTON_CONTROL";

// 按钮事件队列
QueueHandle_t button_event_queue = NULL;

// 按钮状态变量
static bool button_pressed = false;
static bool button_long_pressed = false;
static int64_t last_press_time = 0;
static int64_t last_release_time = 0;
static esp_timer_handle_t button_timer = NULL;

// 按钮定时器回调函数
static void button_timer_callback(void* arg)
{
    if (button_pressed) {
        button_long_pressed = true;
        button_event_t event = {
            .type = BUTTON_EVENT_LONG_PRESS,
            .timestamp = esp_timer_get_time()
        };
        xQueueSend(button_event_queue, &event, 0);
        ESP_LOGI(TAG, "Button long press detected");
    }
}

// 初始化按钮控制
void button_init(void)
{
#if ENABLE_BUTTON_CONTROL
    ESP_LOGI(TAG, "Initializing button control...");
    
    // 创建按钮事件队列
    button_event_queue = xQueueCreate(10, sizeof(button_event_t));
    if (button_event_queue == NULL) {
        ESP_LOGE(TAG, "Failed to create button event queue");
        return;
    }
    
    // 配置按钮GPIO
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << BUTTON_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    ESP_ERROR_CHECK(gpio_config(&io_conf));
    
    // 创建按钮定时器
    esp_timer_create_args_t timer_args = {
        .callback = button_timer_callback,
        .name = "button_timer"
    };
    ESP_ERROR_CHECK(esp_timer_create(&timer_args, &button_timer));
    
    ESP_LOGI(TAG, "Button control initialized on GPIO %d", BUTTON_GPIO);
#else
    ESP_LOGI(TAG, "Button control disabled");
#endif
}

// 获取按钮事件队列
QueueHandle_t button_get_event_queue(void)
{
    return button_event_queue;
}

// 按钮事件处理函数
void button_event_handler(button_event_t event)
{
    switch (event.type) {
        case BUTTON_EVENT_SHORT_PRESS:
            ESP_LOGI(TAG, "Button short press");
            // 切换LED开关状态
            if (led_get_state() == LED_OFF) {
                led_set_state(LED_ON);
            } else {
                led_set_state(LED_OFF);
            }
            break;
            
        case BUTTON_EVENT_LONG_PRESS:
            ESP_LOGI(TAG, "Button long press");
            // 切换到呼吸灯模式
            led_set_state(LED_BREATH);
            break;
            
        case BUTTON_EVENT_DOUBLE_PRESS:
            ESP_LOGI(TAG, "Button double press");
            // 切换到闪烁模式
            led_set_state(LED_BLINK);
            break;
            
        default:
            break;
    }
}

// 按钮任务
void button_task(void *pvParameters)
{
#if ENABLE_BUTTON_CONTROL
    int64_t current_time;
    bool last_button_state = false;
    bool waiting_for_second_click = false;
    int64_t first_click_time = 0;
    bool double_click_handled = false;
    
    while (1) {
        // 读取按钮状态
        bool button_state = (gpio_get_level(BUTTON_GPIO) == BUTTON_ACTIVE_LEVEL);
        current_time = esp_timer_get_time();
        
        // 检测按钮按下
        if (button_state && !last_button_state) {
            button_pressed = true;
            last_press_time = current_time;
            
            // 启动震动反馈
            vibration_start();
            
            if (waiting_for_second_click) {
                // 第二次按下，检查时间间隔
                if (current_time - first_click_time < DOUBLE_CLICK_TIMEOUT_MS * 1000) {
                    // 双击事件
                    button_event_t event = {
                        .type = BUTTON_EVENT_DOUBLE_PRESS,
                        .timestamp = current_time
                    };
                    xQueueSend(button_event_queue, &event, 0);
                    ESP_LOGI(TAG, "Button double press detected");
                    waiting_for_second_click = false;
                    double_click_handled = true;
                } else {
                    // 超时，作为新的单击处理
                    waiting_for_second_click = false;
                    first_click_time = current_time;
                    double_click_handled = false;
                }
            } else {
                // 第一次按下
                first_click_time = current_time;
                double_click_handled = false;
                // 启动长按定时器
                esp_timer_start_once(button_timer, LONG_PRESS_TIMEOUT_MS * 1000);
            }
        }
        
        // 检测按钮释放
        if (!button_state && last_button_state) {
            button_pressed = false;
            last_release_time = current_time;
            
            // 停止震动反馈
            vibration_stop();
            
            // 停止长按定时器
            esp_timer_stop(button_timer);
            
            // 如果不是长按，则处理单击
            if (!button_long_pressed) {
                if (!waiting_for_second_click && !double_click_handled) {
                    // 第一次释放，等待可能的第二次单击
                    waiting_for_second_click = true;
                    first_click_time = last_release_time;
                }
            }
            
            // 重置状态
            button_long_pressed = false;
        }
        
        // 检查单击超时
        if (waiting_for_second_click && !double_click_handled && 
            (current_time - first_click_time >= DOUBLE_CLICK_TIMEOUT_MS * 1000)) {
            // 超时，触发单击事件
            button_event_t event = {
                .type = BUTTON_EVENT_SHORT_PRESS,
                .timestamp = first_click_time
            };
            xQueueSend(button_event_queue, &event, 0);
            ESP_LOGI(TAG, "Button short press detected");
            waiting_for_second_click = false;
        }
        
        last_button_state = button_state;
        vTaskDelay(BUTTON_DEBOUNCE_MS / portTICK_PERIOD_MS);
    }
#else
    // 如果按钮控制被禁用，任务直接退出
    vTaskDelete(NULL);
#endif
} 