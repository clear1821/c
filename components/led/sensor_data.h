/******************************************************************************
// sensor_data.h      传感器数据结构体头文件
//           用于存储所有传感器数据，并提供UDP发送功能
//           考虑字节对齐，确保跨平台兼容性
*******************************************************************************/
#ifndef __SENSOR_DATA_H__
#define __SENSOR_DATA_H__

#include <stdint.h>
#include "rfid.h"  // 包含rc522_status_t类型定义

// 确保字节对齐为1字节，消除不同平台间的对齐差异
#pragma pack(push, 1)

// 传感器数据结构体
typedef struct {
    int32_t weight;           // 体重秤数据，单位：g (4字节)
    int32_t adc_value;        // ADC采集值 (4字节)
    uint8_t rfid_uid[10];     // RFID卡片UID (10字节)
    uint8_t rfid_uid_len;     // RFID卡片UID长度 (1字节)
    uint8_t rfid_status;      // RFID状态 (1字节，使用uint8_t替代枚举类型)
    uint8_t sensor_status;    // 传感器状态 (1字节)
    uint32_t Feed_Amount[3];  // 宠物喂食量 (4字节)
    uint32_t timestamp;       // 时间戳 (4字节)
} sensor_data_t;

// 恢复之前的对齐设置
#pragma pack(pop)

// 计算结构体大小，确保对齐正确
#define SENSOR_DATA_SIZE sizeof(sensor_data_t)

// 函数声明
void sensor_data_init(void);
void sensor_data_update(sensor_data_t *data);
int sensor_data_send_udp(const sensor_data_t *data);
void sensor_data_task(void *pvParameters);

#endif
