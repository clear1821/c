#include <stdio.h>
#include "esp_types.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "soc/timer_group_struct.h"
#include "driver/periph_ctrl.h"
#include "driver/timer.h"
#include "esp_timer.h"
#include "DHT11.H"

//定时器句柄
esp_timer_handle_t fw_timer_handle = 0;
//LED灯标志，用于闪灯
unsigned char led_flag=0;
void fw_timer_callb(void *arg) 
{
	//定时读取温湿度数据
    //DHT11();
}

//定时器初始化
void my_timer_init() 
{
	//定时器结构体初始化
	esp_timer_create_args_t fw_timer = 
	{ 
		.callback =
		&fw_timer_callb, 	//回调函数
		.arg = NULL, 				//参数
		.name = "timer1" 			//定时器名称
	};

	//定时器创建
	esp_err_t err = esp_timer_create(&fw_timer, &fw_timer_handle);
	//周期定时器启动
	err = esp_timer_start_periodic(fw_timer_handle, 3000 * 1000);//1秒回调
	if(err == ESP_OK)
	{
		printf("timer1 cteate and start ok!\r\n");
	}
}