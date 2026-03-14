#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include <driver/adc.h>
#include "string.h"
#include "esp_log.h"
#include "key.h"
#include "Motor_ctrl.h"
#include "Lcd_Driver.h"

uint8_t led_index = 0;
extern uint32_t Feed_Amount[3];
extern uint8_t system_mode;
extern uint8_t system_mode_old;

//返回1表示有键按下，0表示没有键按下
int key_read_key1(void)
{
    if(gpio_get_level(KEY1_IO)==0)//按键按下
    {
        //等待松手
        while(gpio_get_level(KEY1_IO)==0)
        {
            vTaskDelay(1);
        }
        ESP_LOGI("KEY", "key down\r\n");
        return 1;
    }

    return 0;
}

//检测任意按键，返回按下的按键编号（1-4），没有按键按下返回0
int key_read_any(void)
{
    uint8_t key = 0;
    uint16_t count = 0;
    //检测按键1
    if(gpio_get_level(KEY1_IO) == 0)
    {
        //等待松手
        while(gpio_get_level(KEY1_IO) == 0)
        {
            vTaskDelay(1);
        }
        ESP_LOGI("KEY", "key1 down\r\n");
        key = 1;
    }
    //检测按键2
    else if(gpio_get_level(KEY2_IO) == 0)
    {
        //等待松手
        while(gpio_get_level(KEY2_IO) == 0)
        {
            vTaskDelay(1);
        }
        ESP_LOGI("KEY", "key2 down\r\n");
        key = 2;
    }
    //检测按键3
    else if(gpio_get_level(KEY3_IO) == 0)
    {
        //等待松手
        while((gpio_get_level(KEY3_IO) == 0) && (count < 1000))
        {
            vTaskDelay(1);
            printf("key3 IO level: %d\r\n", gpio_get_level(KEY3_IO));
            count ++;
        }
        ESP_LOGI("KEY", "key3 down\r\n");
        key = 3;
    }
    //检测按键4
    else if(gpio_get_level(KEY4_IO) == 0)
    {
        //等待松手
        while(gpio_get_level(KEY4_IO) == 0)
        {
            vTaskDelay(1);
        }
        ESP_LOGI("KEY", "key4 down\r\n");
        key = 4;
    }   
    return key;
}

void key_task(void)
{
    while(1)
    {
        int key = key_read_any();
        if(key != 0)
        {
            //根据按键编号执行相应操作
            switch(key)
            {
                case 1:
                    //按键1按下，设置参数配置模式/正常模式
                    if(system_mode == SYSTEM_MODE_NORMAL)
                    {
                        //保存旧模式
                        system_mode_old = system_mode;
                        system_mode = SYSTEM_MODE_CONFIG;
                        Lcd_Config_Interface(Feed_Amount[0],Feed_Amount[1],Feed_Amount[2]);
                        
                    }
                    else
                    {
                        //保存旧模式
                        system_mode_old = system_mode;
                        system_mode = SYSTEM_MODE_NORMAL;
                        Lcd_Init_Interface();
                    }
                    break;
                case 2:
                    //按键2按下调节参数
                    if(system_mode == SYSTEM_MODE_CONFIG)
                    {
                        // 按键2按下，增大喂食量
                        Feed_Amount[led_index] += 5;
                        if(Feed_Amount[led_index] > 25)
                        {
                            Feed_Amount[led_index] = 25;
                        }
                        // 显示新的喂食量
                        //Display_Parameter(FEED_AMOUNT, Feed_Amount[led_index]);
                    }
                    else
                    {
                        Motor_Set_Direction(Motor_Get_Direction() == FORWARD_STATE ? REVERSE_STATE : FORWARD_STATE);
                    }
                    break;
                case 3:
                    //选择不同动物的喂食量
                    if(system_mode == SYSTEM_MODE_CONFIG)
                    {
                        led_index = (led_index + 1) % 3; 
                    }   
                    break;
                case 4:
                    //控制电机启停/方向
                    // 按键4按下，控制电机启动
                    //按键按下调节参数
                    if(system_mode == SYSTEM_MODE_CONFIG)
                    {
                        // 按键3按下，减少喂食量
                        // 减少喂食量
                        Feed_Amount[led_index] -= 5;

                        if(Feed_Amount[led_index] < 0)
                        {
                            Feed_Amount[led_index] = 0;
                        }
                        // 显示新的喂食量
                        //Display_Parameter(FEED_AMOUNT, Feed_Amount[led_index]);
                    }
                    else
                    {     
                        printf("key4 down, Motor_Get_Status = %d\r\n",Motor_Get_Status());
                        if(1 == Motor_Get_Status())
                        {
                            // 电机运行中，按键4按下，控制电机停止
                            Motor_Stop();
                        }
                        else
                        {
                            // 电机停止中，按键4按下，控制电机启动
                            Motor_Start();
                        }
                    }
                    break;
            }
        }
        vTaskDelay(100);
    }
}
//按键初始化
void initKey()
{
    //按键选择和设置为IO输入
    gpio_pad_select_gpio(KEY1_IO);
    gpio_set_direction(KEY1_IO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(KEY1_IO, GPIO_PULLUP_ONLY);
    gpio_pad_select_gpio(KEY2_IO);
    gpio_set_direction(KEY2_IO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(KEY2_IO, GPIO_PULLUP_ONLY);
    gpio_pad_select_gpio(KEY3_IO);
    gpio_set_direction(KEY3_IO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(KEY3_IO, GPIO_PULLUP_ONLY);
    gpio_pad_select_gpio(KEY4_IO);
    gpio_set_direction(KEY4_IO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(KEY4_IO, GPIO_PULLUP_ONLY);
}