#ifndef VIBRATION_CONTROL_H
#define VIBRATION_CONTROL_H

#include "driver/gpio.h"

// 启用/禁用震动功能
#define ENABLE_VIBRATION    1   // 1=启用震动，0=禁用震动

// 震动模块GPIO定义
#define VIBRATION_GPIO      5   // 震动模块连接的GPIO

// 震动时间定义
#define VIB_SINGLE_CLICK_MS     150    // 单击震动时间
#define VIB_DOUBLE_CLICK_MS     100    // 双击单次震动时间
#define VIB_LONG_PRESS_MS       300    // 长按震动时间
#define VIB_INSTANT_FEEDBACK_MS 50     // 即时反馈最小震动时间

// 函数声明
void vibration_init(void);
void vibration_start(void);
void vibration_stop(void);
void vibration_test(void);

#endif // VIBRATION_CONTROL_H 