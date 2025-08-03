# ESP32-S3 LED与触摸按钮控制项目

这是一个基于ESP32-S3的LED控制项目，通过触摸按钮来控制LED的不同状态。

## 硬件要求
- ESP32-S3开发板
- LED（连接到GPIO4）
- TTP223触摸按钮模块（连接到GPIO9）

## 功能说明
- **LED状态**:
  - 长亮：LED持续点亮
  - 关闭：LED熄灭
  - 闪烁：LED以固定频率闪烁
  - 呼吸：LED亮度逐渐增加然后减少，形成呼吸效果

- **按钮控制**:
  - 单击：切换LED开/关状态（如果关闭则打开为长亮，如果长亮则关闭）
  - 双击：LED进入闪烁模式
  - 长按：LED进入呼吸模式

## 编译和烧录
使用ESP-IDF环境编译和烧录项目：

```bash
cd led_touch_control
idf.py build
idf.py -p [PORT] flash monitor
```

## 技术实现
- 使用LEDC模块控制LED亮度
- 通过GPIO中断检测触摸按钮状态变化
- 利用FreeRTOS任务处理LED不同模式和按钮事件

## 文件结构
- `main/led_touch_control_main.c`: 主程序代码
- `main/CMakeLists.txt`: 组件CMake配置
- `CMakeLists.txt`: 项目CMake配置 