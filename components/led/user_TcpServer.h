#ifndef _USER_TCP_SERVER_H_
#define _USER_TCP_SERVER_H_

#include <string.h>
#include <sys/socket.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_wifi.h"
#include "esp_event_loop.h"
#include "esp_log.h"

#define TCP_SERVER_PORT           10000               //端口号，TCP服务端
#define WIFI_CONNECTED_BIT BIT0         

extern EventGroupHandle_t tcp_event_group;                     //wifi建立成功信号量
extern bool g_rxtx_need_restart;


extern void lcd_display(int s);
extern void tcp_server_connect(void *pvParameters);


#endif
