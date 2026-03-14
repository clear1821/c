#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "driver/adc.h"

#define TAG  "ADC"
// ADC所接的通道
#define ADC1_TEST_CHANNEL ADC1_CHANNEL_6

// ADC初始化
// ADC_ATTEN_DB_0:表示参考电压为1.1V
// ADC_ATTEN_DB_2_5:表示参考电压为1.5V
// ADC_ATTEN_DB_6:表示参考电压为2.2V
// ADC_ATTEN_DB_11:表示参考电压为3.9V
void adc_Init()
{
    // 12位分辨率
    adc1_config_width(ADC_WIDTH_12Bit);
    //设置通道3和1.1V参考电压
    adc1_config_channel_atten(ADC1_TEST_CHANNEL, ADC_ATTEN_0db);
}

//获取ADC值
int32_t get_adc_value(void)
{
    uint16_t read_raw = 0;
    read_raw = adc1_get_raw(ADC1_TEST_CHANNEL); // ADC的读取
    // ADC的结果转换成电压
    //参考电压是1.1V，所以是1100mV，12位分辨率，所以是4096
    // printf("adc=%d.%dmv", read_raw, (read_raw * 1100) / 4096);
    ESP_LOGI(TAG,"adc=%d.%dmv", read_raw, (read_raw * 1100) / 4096);
    vTaskDelay(100);
    return (read_raw * 1100) / 4096;
}