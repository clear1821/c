#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "led_strip.h"
#include "led.h"
#include "key.h"
#include "my_adc.h"
#include "DHT11.h"
#include "my_timer.h"
#include "Lcd_Driver.h"
#include "HX711.h"
#include "user_wifi.h"
#include "user_TcpServer.h"
#include "tcp_commond.h"
#include "rfid.h"
#include "Motor_ctrl.h"
#include "esp_task_wdt.h"
#include "sensor.h"

uint8_t s_led_state = 0;
uint32_t Feed_Amount[3] = {15,5,10};  //阿柴、土松、虽然
uint8_t system_mode = SYSTEM_MODE_NORMAL;
uint8_t system_mode_old = SYSTEM_MODE_NORMAL;
uint8_t pet_str[20] = "";
uint8_t update_flag = 0;
uint8_t jinshi[] = "正在进食";
uint8_t Feed_Weight[20] = "";

#define TAG "main"

//执行指令回调函数
void command_callback(tcp_command_t cmd) 
{
    switch (cmd) 
    {
        case CMD_RED_ON:
            led_red();
            break;
            
        case CMD_RED_OFF:
            led_off();
            break;
            
        case CMD_LED_STATUS:
            //ESP_LOGI(TAG,">>> LED status=%s\n", red_led_status ? "ON" : "OFF");
            // 可以通过TCP发送状态回去
            //char status_msg[50];
            //sprintf(status_msg, "红灯状态：%s\n", red_led_status ? "开" : "关");
            break;
            
        case CMD_TEST_CONNECTION:
            ESP_LOGI(TAG,">>> connect test success\n");
            break;
            
        case CMD_UNKNOWN:
            ESP_LOGI(TAG,">>> unknow commond\n");
            break;
        case CMD_MOTOR_ON:
            Motor_Start();
            break;
        case CMD_MOTOR_OFF:
            Motor_Stop();
            break;
        case CMD_MOTOR_FORWARD:
            Motor_Set_Direction(FORWARD_STATE);
            break;
        case CMD_MOTOR_REVERSE:
            Motor_Set_Direction(REVERSE_STATE);
            break;
    }
    vTaskDelay(CONFIG_BLINK_PERIOD / portTICK_PERIOD_MS);  //增加延时，释放CPU控制权
}

//喂食回调函数
void pet_callback(pet_type_t pet)
{
    switch(pet)
    {
        case PET_CAT:
        {
            //小猫
            strcpy((char*)pet_str, "阿柴");
            sprintf((char*)Feed_Weight,"喂食量：%2dg",Feed_Amount[0]);
            led_red();                   
            //光电检测
            if(ANIMAL_DETECTED == get_sensor_status())
            {
                Auto_Feed(Feed_Amount[0]);
            }
            else
            {
                Motor_Stop(); 
            }
            break;
        }
        case PET_DOG:
        {
            //小狗
            strcpy((char*)pet_str, "土松");
            sprintf((char*)Feed_Weight,"喂食量：%2dg",Feed_Amount[1]);
            led_green();
            //光电检测
            if(ANIMAL_DETECTED == get_sensor_status())
            {
                Auto_Feed(Feed_Amount[1]);
            }
            else
            {
                Motor_Stop(); 
            }
            break;
        }
        case PET_FROG:
        {
            //小蛤蟆
            strcpy((char*)pet_str, "虽然");
            sprintf((char*)Feed_Weight,"喂食量：%2dg",Feed_Amount[2]);
            led_blue();
            //光电检测
            if(ANIMAL_DETECTED == get_sensor_status())
            {
                Auto_Feed(Feed_Amount[2]);
            }
            else
            {
                Motor_Stop(); 
            }
            break;
        }
        default:
            memset(pet_str,0,20);
            ESP_LOGI(TAG,">>> Unregistered Personel\n");
    }

    update_flag = 1;
}

void app_main(void)
{
    uint8_t weight_str[20] = "初始化中...";

    /* Configure the peripheral according to the LED type */
    configure_led();
    initKey();
    my_timer_init();
    Motor_GPIO_Init();
    sensor_init();
    lcdInit();
    Lcd_Init_Interface();


    // 1. 注册回调函数
    register_callback(command_callback);
    register_callback_rfid(pet_callback);
        //nvs初始化 
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) 
    {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // 初始化HX711
    Init_HX711pin(); 
    // 获取皮重（确保秤上没有物品）
    printf("请确保秤上没有物品，3秒后开始校准...\n");
    vTaskDelay(3000 / portTICK_PERIOD_MS); 
    Get_Maopi();
    printf("皮重校准完成: %d\n", Weight_Maopi);

    //启动WiFi
#ifdef WIFI_AP
    wifi_init_ap();//启动WIFI的AP
#else
    wifi_init_sta();//启动WIFI的STA
#endif

    //新建一个tcp连接任务
    xTaskCreate(&tcp_server_connect, "tcp_server_connect", 4096, NULL, 5, NULL);

    //新建一个RFID探测任务
    xTaskCreate(&rfid_detect, "rfid_detect", 4096, NULL, 1, NULL);

    // 创建电机控制任务
    xTaskCreate(&Motor_Control_Task, "MotorCtrl", 2048, NULL, 2, NULL);

    // 创建按键控制任务
    xTaskCreate(&key_task, "key_task", 2048, NULL, 2, NULL);
    while (1) 
    {
        // 定期喂看门狗（防止超时）
        esp_task_wdt_reset();
        vTaskDelay(CONFIG_BLINK_PERIOD / portTICK_PERIOD_MS);  //增加延时，释放CPU控制权
   
        //称重
        Get_Weight();    
        if (Flag_Error) 
        {
            ESP_LOGE(TAG,"HX711 read error!\n");
        } 
        else 
        {
            if (Weight_Shiwu < 0) 
            {
                Weight_Shiwu = 0;
            }

            if(Weight_Shiwu > 999)
            {
                Weight_Shiwu = 999;
            }
            ESP_LOGI(TAG,"current weight: %d g\n", Weight_Shiwu);
            sprintf((char*)weight_str, "剩余食量：%3dg", Weight_Shiwu);
        }

        if(system_mode == SYSTEM_MODE_NORMAL)
        {         
            Gui_DrawFont_GBK16(10,48,BLACK,GREEN,(uint8_t *)weight_str);

            if(1 == update_flag)
            {
                update_flag = 0;
                Gui_DrawFont_GBK16(20,96,RED,GREEN,pet_str);
                Gui_DrawFont_GBK16(53,96,BLACK,GREEN,jinshi);
                Gui_DrawFont_GBK16(20,111,BLACK,GREEN,Feed_Weight);
                vTaskDelay(CONFIG_BLINK_PERIOD / portTICK_PERIOD_MS);
                vTaskDelay(CONFIG_BLINK_PERIOD / portTICK_PERIOD_MS);
                led_off();
                Lcd_ClearLine(6,GREEN);
                Lcd_ClearLine(7,GREEN);
            }
        }
        else if(system_mode == SYSTEM_MODE_CONFIG)
        {
            uint8_t str0[5] = "";
            uint8_t str1[5] = "";
            uint8_t str2[5] = "";
            uint8_t tip0[] = ">";
            uint8_t tip1[] = " ";

            sprintf((char *)str0, "%02dg", Feed_Amount[0]);
            sprintf((char *)str1, "%02dg", Feed_Amount[1]);
            sprintf((char *)str2, "%02dg", Feed_Amount[2]); 
            Gui_DrawFont_GBK16(90,67,YELLOW,GREEN,str0);
            Gui_DrawFont_GBK16(90,84,YELLOW,GREEN,str1);
            Gui_DrawFont_GBK16(90,100,YELLOW,GREEN,str2);

            if(led_index == 0)
            {
                Gui_DrawFont_GBK16(1,67,BLACK,GREEN,tip0);
                Gui_DrawFont_GBK16(1,84,BLACK,GREEN,tip1);
                Gui_DrawFont_GBK16(1,100,BLACK,GREEN,tip1);
            }
            else if(led_index == 1)
            {
                Gui_DrawFont_GBK16(1,84,BLACK,GREEN,tip0);
                Gui_DrawFont_GBK16(1,100,BLACK,GREEN,tip1);
                Gui_DrawFont_GBK16(1,67,BLACK,GREEN,tip1);
            }
            else if(led_index == 2)
            {
                Gui_DrawFont_GBK16(1,100,BLACK,GREEN,tip0);
                Gui_DrawFont_GBK16(1,84,BLACK,GREEN,tip1);
                Gui_DrawFont_GBK16(1,67,BLACK,GREEN,tip1);
            }
        }   
    }
}
