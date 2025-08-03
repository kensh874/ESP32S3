#ifndef ASR_CONTROL_H
#define ASR_CONTROL_H

#include "driver/uart.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "led_control.h"

// 启用/禁用语音控制
#define ENABLE_VOICE_CONTROL 1  // 1=启用语音控制，0=禁用语音控制

// 语音命令/关键词
#define ASR_CMD_WIFI_STATUS "wifi_status"

// ASR PRO语音识别模块引脚定义
#define ASR_UART_NUM        UART_NUM_2
#define ASR_TXD_PIN         17  // ESP32的TX连接到ASR的RXD
#define ASR_RXD_PIN         18  // ESP32的RX连接到ASR的TXD
#define ASR_BUSY_PIN        42  // 可选，连接到模块BUSY引脚

// ASR PRO命令定义（识别结果的原始词）
#define ASR_CMD_HEADER          0xA5              // 帧头
#define ASR_CMD_RECOGNITION     0x02              // 语音识别结果命令
#define ASR_CMD_WAKEUP          0x03              // 唤醒命令
#define ASR_CMD_SLEEP           0x04              // 休眠命令
#define ASR_CMD_RESET           0x05              // 重置命令

// 识别到后让模块播报用的接口（例如 WIFI_CONNECTED/WIFI_DISCONNECTED）
void send_to_asr(const char *msg);

// 备用自定义 TTS（用于“状态未知”等不在内置词表的反馈）
void asr_pro_tts_speak(const char *text);

// 主接口
void asr_init(void);
void asr_task(void *pvParameters);
void asr_send_command(uint8_t cmd, uint8_t *data, uint8_t len);
void send_to_asr(const char *msg);

#endif // ASR_CONTROL_H