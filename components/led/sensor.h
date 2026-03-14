#ifndef _SENSOR_H_
#define _SENSOR_H_

#include "esp_attr.h"     // ESP32特定属性
#include "sdkconfig.h"    // 配置系统
#include "freertos/FreeRTOS.h"  // FreeRTOS也定义了这些类型


// 引脚定义
#define SENSOR_PIN   45   // 光电传感器

// 动物事件队列消息
typedef struct {
    uint8_t sensor_state;   // 传感器状态
    uint32_t timestamp;     // 时间戳
} AnimalEvent_t;

// 系统状态枚举
typedef enum {
    ANIMAL_DETECTED,    // 检测到动物
    SYSTEM_IDLE,        // 空闲状态
} SystemState;

uint8_t get_sensor_status();
void sensor_init();
#endif