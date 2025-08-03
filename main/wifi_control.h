#ifndef WIFI_CONTROL_H
#define WIFI_CONTROL_H

#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "freertos/event_groups.h"
#include <stdbool.h>

// WiFi连接事件位
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

typedef enum {
    WIFI_STATUS_DISCONNECTED,
    WIFI_STATUS_CONNECTING,
    WIFI_STATUS_CONNECTED,
    WIFI_STATUS_UNKNOWN
} wifi_status_t;

/**
 * @brief 初始化WiFi并连接到指定的AP
 */
esp_err_t wifi_init_sta(const char *ssid, const char *password);

/**
 * @brief 检查WiFi是否连上（简易布尔接口）
 */
bool wifi_is_connected(void);

/**
 * @brief 测试互联网连接
 */
esp_err_t wifi_test_internet_connection(void);

/**
 * @brief 返回更丰富的原始状态
 */
wifi_status_t wifi_get_raw_status(void);

/**
 * @brief 把状态转换为人类可读的中文字符串
 */
const char* wifi_status_to_string(wifi_status_t st);

#endif /* WIFI_CONTROL_H */