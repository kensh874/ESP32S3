#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <inttypes.h>  // 添加这个头文件用于PRId64等宏
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/portmacro.h"  // 添加这个头文件以获取 portMAX_DELAY
#include "driver/gpio.h"
#include "driver/ledc.h"
#include "esp_log.h"
#include "driver/touch_pad.h"
#include "esp_timer.h"
#include "driver/uart.h"
#include "nvs_flash.h"
#include "led_control.h"
#include "button_control.h"
#include "vibration_control.h"
#include "asr_control.h"
#include "wifi_control.h"
#include "esp_vfs_dev.h"
static const char *TAG = "LED_TOUCH_CONTROL";

// WiFi配置
#define WIFI_SSID "CMCC-502"
#define WIFI_PASS "Xjq19861223"

// 主LED和按钮事件处理任务
static void led_button_control_task(void *pvParameter)
{
    button_event_t event;
    QueueHandle_t button_queue = button_get_event_queue();
    
    while (1) {
        if (xQueueReceive(button_queue, &event, portMAX_DELAY)) {
            button_event_handler(event);
        }
    }
}

// WiFi连接和测试任务
static void wifi_connection_task(void *pvParameter)
{
    ESP_LOGI(TAG, "WiFi连接任务启动");
    
    // 初始化WiFi并连接到AP
    esp_err_t ret = wifi_init_sta(WIFI_SSID, WIFI_PASS);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi连接失败");
        vTaskDelete(NULL);
        return;
    }
    
    // 等待5秒，确保网络稳定
    vTaskDelay(5000 / portTICK_PERIOD_MS);
    
    // 测试互联网连接
    ESP_LOGI(TAG, "测试互联网连接...");
    ret = wifi_test_internet_connection();
    if (ret == ESP_OK) {
        ESP_LOGI(TAG, "互联网连接测试成功");
    } else {
        ESP_LOGE(TAG, "互联网连接测试失败");
    }
    
    // 任务完成后不删除，保持WiFi连接
    bool last_wifi_status = false;  // 记录上一次的 WiFi 状态

    while (1) {
        vTaskDelay(10000 / portTICK_PERIOD_MS);  // 每 10 秒检查一次
        
        bool current_wifi_status = wifi_is_connected();
        
        // 状态变化检测（连接或断开）
        if (current_wifi_status != last_wifi_status) { // 如果WiFi状态发生变化
            if (current_wifi_status) {
                send_to_asr("wifi_connected");
                
            } else {
                send_to_asr("wifi_disconnected");
            }
        }
        
        // 已连接时每分钟心跳提示
        if (current_wifi_status) {
            static uint32_t last_log_time = 0;
            uint32_t current_time = xTaskGetTickCount() * portTICK_PERIOD_MS;
            
            if (current_time - last_log_time >= 300000) {  // 60秒=1分钟
                ESP_LOGI(TAG, "WiFi 状态: 已连接（心跳检测）");
                last_log_time = current_time;
            }
        }
        
        last_wifi_status = current_wifi_status;  // 更新状态
    }
}

void app_main(void)
{
    ESP_LOGI(TAG, "LED Touch Control started");
    
    // 初始化NVS闪存，WiFi需要使用
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);
    
    // 初始化各个模块
    led_init();
    button_init();
    vibration_init();
    asr_init();
    
    // 创建任务
    xTaskCreate(button_task, "button_task", 4096, NULL, 10, NULL);
    xTaskCreate(led_blink_task, "led_blink_task", 4096, NULL, 10, NULL);
    xTaskCreate(led_breath_task, "led_breath_task", 4096, NULL, 10, NULL);
    xTaskCreate(led_button_control_task, "led_button_control_task", 4096, NULL, 10, NULL);
    
#if ENABLE_VOICE_CONTROL
    // 创建ASR PRO语音识别任务
    xTaskCreate(asr_task, "asr_task", 8192, NULL, 10, NULL);
    ESP_LOGI(TAG, "Voice control task started");
#endif
    
    // 启动测试 - 开机时震动一下表示震动模块工作正常
    vibration_test();
    
    // 创建WiFi连接任务
    xTaskCreate(wifi_connection_task, "wifi_connection_task", 4096, NULL, 10, NULL);
}