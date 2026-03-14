#include "sensor.h"
#include "driver/gpio.h"
#include "freertos/task.h"
#include "soc/gpio_reg.h"

void sensor_sensor_init()
{
    // 光电传感器输入配置（使用内部上拉）
    gpio_config_t sensor_conf = {
        .pin_bit_mask = (1ULL << SENSOR_PIN),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_ENABLE,    // 启用上拉电阻
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE       // 双边沿触发中断
    };
    gpio_config(&sensor_conf);
}

#if 0
// 光电传感器中断处理程序
static void IRAM_ATTR sensor_isr_handler(void* arg) 
{
    uint8_t sensor_state = gpio_get_level(SENSOR_PIN);
    printf("animal sensor_state %d\r\n",sensor_state);
    AnimalEvent_t event = 
    {
        .sensor_state = sensor_state,
        .timestamp = xTaskGetTickCount() * portTICK_PERIOD_MS
    };
}
#endif

//获取光电传感器状态
uint8_t get_sensor_status()
{
    return gpio_get_level(SENSOR_PIN)?SYSTEM_IDLE : ANIMAL_DETECTED;
}

void sensor_init()
{
    sensor_sensor_init();

    // 安装光电传感器中断
    //gpio_install_isr_service(0);
    //gpio_isr_handler_add(SENSOR_PIN, sensor_isr_handler, NULL);
}