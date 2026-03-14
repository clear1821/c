// HX711.c
#include "HX711.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

uint32_t HX711_Buffer = 0;
uint32_t Weight_Maopi = 0;
int32_t Weight_Shiwu = 0;
uint8_t Flag_Error = 0;

// 微秒延时函数
void HX711_DelayUs(uint32_t us) {
    uint64_t start = esp_timer_get_time();
    while (esp_timer_get_time() - start < us);
}

// 初始化HX711引脚
void Init_HX711pin(void) {
    // 配置SCK引脚为输出
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << HX711_SCK_PIN),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&io_conf);
    
    // 配置DOUT引脚为输入，使用内部上拉
    io_conf.pin_bit_mask = (1ULL << HX711_DOUT_PIN);
    io_conf.mode = GPIO_MODE_INPUT;
    io_conf.pull_up_en = GPIO_PULLUP_ENABLE;
    gpio_config(&io_conf);
    
    // 初始化SCK为低电平
    gpio_set_level(HX711_SCK_PIN, 0);
}

// 读取HX711数据（增益128）
uint32_t HX711_Read(void) {
    uint32_t count = 0;
    uint8_t i = 0;
    
    // 1. 准备阶段
    gpio_set_level(HX711_SCK_PIN, 0);
    HX711_DelayUs(1);
    
    // 2. 等待HX711准备就绪（DOUT变低）
    uint32_t timeout = 100000; // 超时计数
    while (gpio_get_level(HX711_DOUT_PIN)) {
        HX711_DelayUs(1);
        if (timeout-- == 0) {
            Flag_Error = 1; // 设置错误标志
            return 0;       // 超时返回0
        }
    }
    
    // 3. 读取24位数据
    for (i = 0; i < 24; i++) {
        gpio_set_level(HX711_SCK_PIN, 1);  // 时钟上升沿
        HX711_DelayUs(1);
        gpio_set_level(HX711_SCK_PIN, 0);  // 时钟下降沿
        HX711_DelayUs(1);
        
        count <<= 1;  // 左移一位
        if (gpio_get_level(HX711_DOUT_PIN)) {
            count++;
        }
    }
    
    // 4. 第25个脉冲设置增益128
    gpio_set_level(HX711_SCK_PIN, 1);
    count = count ^ 0x800000;  // 符号位处理
    HX711_DelayUs(1);
    gpio_set_level(HX711_SCK_PIN, 0);
    
    Flag_Error = 0; // 清除错误标志
    return count;
}

// 获取皮重（零点）
void Get_Maopi(void) {
    uint32_t sum = 0;
    uint8_t times = 10;
    
    // 取10次平均值
    for (uint8_t i = 0; i < times; i++) {
        sum += HX711_Read();
        vTaskDelay(5 / portTICK_PERIOD_MS); // 延时5ms
    }
    Weight_Maopi = sum / times;
}

// 称重计算
void Get_Weight(void) {
    uint32_t sum = 0;
    uint8_t times = 5;
    
    // 取5次平均值减少噪声
    for (uint8_t i = 0; i < times; i++) 
    {
        HX711_Buffer = HX711_Read();
        if (!Flag_Error) { // 只有在没有错误时才累加
            sum += HX711_Buffer;
        }
        vTaskDelay(2 / portTICK_PERIOD_MS);
    }
    
    if (!Flag_Error) 
    {
        HX711_Buffer = sum / times;
        
        if (HX711_Buffer > Weight_Maopi) 
        {
            Weight_Shiwu = HX711_Buffer - Weight_Maopi; // 减去皮重
            
            // 根据校准参数计算实际重量
            Weight_Shiwu = (int32_t)((float)Weight_Shiwu / GapValue);
        }
         else 
        {
            Weight_Shiwu = 0; // 重量小于皮重，视为0
        }
    } 
    else 
    {
        Weight_Shiwu = -1; // 错误时返回-1
    }
}

// 可选：简易滤波版本
int32_t Get_Weight_Filtered(void) {
    static int32_t weight_history[5] = {0};
    static uint8_t index = 0;
    
    Get_Weight();
    
    if (Weight_Shiwu >= 0) 
    { // 只记录有效数据
        weight_history[index] = Weight_Shiwu;
        index = (index + 1) % 5;
        
        // 计算移动平均值
        int32_t sum = 0;
        uint8_t count = 0;
        for (uint8_t i = 0; i < 5; i++) 
        {
            if (weight_history[i] > 0) 
            {
                sum += weight_history[i];
                count++;
            }
        }
        
        if (count > 0) {
            return sum / count;
        }
    }
    
    return Weight_Shiwu;
}

//获取重量值
int32_t get_Weight(void)
{   
    return Get_Weight_Filtered();
}