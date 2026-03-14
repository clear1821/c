/******************************************************************************
// sensor_data.c      传感器数据结构体源文件
//           实现传感器数据的更新和UDP发送功能
//           考虑字节对齐，确保跨平台兼容性
*******************************************************************************/
#include "sensor_data.h"
#include "HX711.h"
#include "my_adc.h"
#include "rfid.h"
#include "sensor.h"
#include "user_udp.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"
#include "esp_log.h"

// 日志标签
#define TAG "SENSOR_DATA"
extern uint32_t Feed_Amount[3];

// 传感器数据更新函数
void sensor_data_update(sensor_data_t *data) {
    if (data == NULL) {
        ESP_LOGE(TAG, "传感器数据指针为空");
        return;
    }

    // 获取当前时间戳
    data->timestamp = esp_timer_get_time() / 1000; // 毫秒级时间戳

    // 获取喂食量数据
    for (int i = 0; i < 3; i++) {
        data->Feed_Amount[i] = Feed_Amount[i];
    }   
    
    // 获取体重数据
    data->weight = ntohl(get_Weight());
    
    // 获取ADC值
    data->adc_value = get_adc_value();
    
    // 获取RFID UID
    uint8_t *uid_ptr = get_rfid_uid();
    if (uid_ptr != NULL) {
        data->rfid_uid_len = get_rfid_uid_len();
        // 复制UID数据
        for (int i = 0; i < data->rfid_uid_len && i < sizeof(data->rfid_uid); i++) {
            data->rfid_uid[i] = uid_ptr[i];
        }
    } else {
        data->rfid_uid_len = 0;
        memset(data->rfid_uid, 0, sizeof(data->rfid_uid));
    }
    
    // 获取RFID状态
    data->rfid_status = (uint8_t)get_rfid_status();
    
    // 获取传感器状态
    data->sensor_status = get_sensor_status();
    
    // 打印传感器数据（调试用）
    ESP_LOGI(TAG, "sensor data update:");
    ESP_LOGI(TAG, "  weight: %d g", data->weight);
    ESP_LOGI(TAG, "  ADC data: %d", data->adc_value);
    ESP_LOGI(TAG, "  RFID uid len: %d", data->rfid_uid_len);
    ESP_LOGI(TAG, "  RFID status: %d", data->rfid_status);
    ESP_LOGI(TAG, "  sensor status: %d", data->sensor_status);
    ESP_LOGI(TAG, "  timestamp: %d ms", data->timestamp);
}

// 通过UDP发送传感器数据
int sensor_data_send_udp(const sensor_data_t *data) {
    if (data == NULL) {
        ESP_LOGE(TAG, "传感器数据指针为空");
        return -1;
    }

    // 发送数据到云端
    udp_send_data((char *)data, SENSOR_DATA_SIZE);
    
    return SENSOR_DATA_SIZE;
}

// 传感器数据任务 - 定期更新和发送数据
void sensor_data_task(void *pvParameters) {
    // 初始化传感器数据结构体
    sensor_data_t sensor_data = {0};
    
    // 定期更新和发送数据
    while (1) {
        // 更新传感器数据
        sensor_data_update(&sensor_data);
        
        // 发送数据到云端
        sensor_data_send_udp(&sensor_data);
        
        // 延迟10秒（可根据实际需求调整）
        vTaskDelay(10000 / portTICK_PERIOD_MS);
    }
}
