#include <stdio.h>
#include <string.h>
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "asr_control.h"
#include "led_control.h"
#include "wifi_control.h"

static const char *TAG = "ASR_CONTROL";

#define BUF_SIZE 256

// 语音识别命令
#define ASR_CMD_LED_ON     "on"
#define ASR_CMD_LED_OFF    "off"
#define ASR_CMD_LED_BLINK  "blink"
#define ASR_CMD_LED_BREATH "breathe"
#define ASR_CMD_WIFI_STATUS_TRIGGER "wifi_status"

// BUSY 等待（假设高电平表示忙，低电平表示空闲）
static void wait_asr_ready(void) {
    int timeout = 100; // 最多等 100 * 5ms = 500ms
    while (timeout-- > 0) {
        int level = gpio_get_level(ASR_BUSY_PIN);
        if (level == 0) break; // 0 表示空闲，确认实际逻辑如有反过来改成 level == 1
        vTaskDelay(pdMS_TO_TICKS(5));
    }
}

// 发送纯中文短词给 ASR PRO（用于路径一：ASR PRO 用收到词触发播整句）
void send_to_asr(const char *msg)
{
    if (!msg) return;

    wait_asr_ready(); // 等模块空闲

    int len = strlen(msg);
    ESP_LOGI(TAG, "回复 ASR PRO: '%s'", msg);
    printf(">>> 发送字节: ");
    for (int i = 0; i < len; i++) {
        printf("%02X ", (unsigned char)msg[i]);
    }
    printf("\n");

    uart_write_bytes(ASR_UART_NUM, msg, len);
    uart_wait_tx_done(ASR_UART_NUM, pdMS_TO_TICKS(50));
}

void asr_pro_tts_speak(const char *text) {
    ESP_LOGI(TAG, "[TTS] %s", text);
    // 如果需要直接让模块讲整句，可以在此封装发送
    // uart_write_bytes(ASR_UART_NUM, text, strlen(text));
}

static void process_asr_uart(uint8_t *data, int len)
{
    char cmd[64] = {0};
    if (len <= 0) return;

    int cmd_len = 0;
    for (int i = 0; i < len && cmd_len < (int)(sizeof(cmd) - 1); i++) {
        if (data[i] != '\r' && data[i] != '\n' && data[i] != 0) {
            cmd[cmd_len++] = data[i];
        }
    }
    cmd[cmd_len] = '\0';

    ESP_LOGI(TAG, "UART2 收到识别/触发: '%s'", cmd);

    if (strcmp(cmd, ASR_CMD_LED_ON) == 0) {
        ESP_LOGI(TAG, "执行命令: 打开LED");
        led_set_state(LED_ON);
        return;
    } else if (strcmp(cmd, ASR_CMD_LED_OFF) == 0) {
        ESP_LOGI(TAG, "执行命令: 关闭LED");
        led_set_state(LED_OFF);
        return;
    } else if (strcmp(cmd, ASR_CMD_LED_BLINK) == 0) {
        ESP_LOGI(TAG, "执行命令: LED闪烁");
        led_set_state(LED_BLINK);
        return;
    } else if (strcmp(cmd, ASR_CMD_LED_BREATH) == 0) {
        ESP_LOGI(TAG, "执行命令: LED呼吸");
        led_set_state(LED_BREATH);
        return;
    }

    if (strcmp(cmd, ASR_CMD_WIFI_STATUS_TRIGGER) == 0 || strcmp(cmd, "网络状态") == 0) {
        ESP_LOGI(TAG, "执行命令：查询 WiFi 状态");

        wifi_status_t st = wifi_get_raw_status();
        const char *status = wifi_status_to_string(st); // "已连接"/"未连接"/...

        send_to_asr(status);
        return;
    }

    ESP_LOGI(TAG, "未知语音命令: %s", cmd);
}

void asr_init(void)
{
#if ENABLE_VOICE_CONTROL
    ESP_LOGI(TAG, "Initializing ASR control...");

    // 初始化 BUSY 引脚为输入
    gpio_reset_pin(ASR_BUSY_PIN);
    gpio_set_direction(ASR_BUSY_PIN, GPIO_MODE_INPUT);

    uart_config_t uart_cfg = {
        .baud_rate = 9600,  // 与 ASR PRO 保持一致
        .data_bits = UART_DATA_8_BITS,
        .parity = UART_PARITY_DISABLE,
        .stop_bits = UART_STOP_BITS_1,
        .flow_ctrl = UART_HW_FLOWCTRL_DISABLE,
        .source_clk = UART_SCLK_DEFAULT
    };

    ESP_ERROR_CHECK(uart_param_config(ASR_UART_NUM, &uart_cfg));
    ESP_ERROR_CHECK(uart_set_pin(ASR_UART_NUM, ASR_TXD_PIN, ASR_RXD_PIN, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE));
    ESP_ERROR_CHECK(uart_driver_install(ASR_UART_NUM, BUF_SIZE, BUF_SIZE, 0, NULL, 0));

    ESP_LOGI(TAG, "ASR control initialized on UART %d (TX: %d, RX: %d)",
             ASR_UART_NUM, ASR_TXD_PIN, ASR_RXD_PIN);
#else
    ESP_LOGI(TAG, "Voice control disabled");
#endif
}

void asr_task(void *pvParameters)
{
#if ENABLE_VOICE_CONTROL
    uint8_t buf[BUF_SIZE];
    while (1) {
        int len = uart_read_bytes(ASR_UART_NUM, buf, BUF_SIZE - 1, pdMS_TO_TICKS(100));
        if (len > 0) {
            if (len >= BUF_SIZE) len = BUF_SIZE - 1;
            buf[len] = 0;
            process_asr_uart(buf, len);
        }
    }
#else
    vTaskDelete(NULL);
#endif
}