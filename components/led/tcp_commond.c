#include "tcp_commond.h"
#include <string.h>
#include <stdio.h>
#include "esp_log.h"


#define TAG "CMD"

// 全局回调函数
static callback_t control_callback = NULL;

// 注册回调函数
void register_callback(callback_t cb) 
{
    control_callback = cb;
    ESP_LOGI(TAG,"callback func register success!");
}

// 处理收到的指令
void process_command(const char* data) 
{
    if (data == NULL) {
        return;
    }
    
    // 去掉换行符
    char cmd[50];
    strcpy(cmd, data);
    for (int i = 0; cmd[i] != '\0'; i++) 
    {
        if (cmd[i] == '\n' || cmd[i] == '\r') 
        {
            cmd[i] = '\0';
            break;
        }
    }
    
    ESP_LOGI(TAG,"recv cmd: %s\n", cmd);
    
    // 判断是什么指令
    tcp_command_t command = CMD_UNKNOWN;
    
    if (strcmp(cmd, "RED_ON") == 0) 
    {
        command = CMD_RED_ON;
    }
    else if (strcmp(cmd, "RED_OFF") == 0) 
    {
        command = CMD_RED_OFF;
    }
    else if (strcmp(cmd, "LED_STATUS") == 0) 
    {
        command = CMD_LED_STATUS;
    }
    else if (strcmp(cmd, "TEST") == 0) 
    {
        command = CMD_TEST_CONNECTION;
    }
    else if (strcmp(cmd, "MOTOR_ON") == 0) 
    {
        command = CMD_MOTOR_ON;
    }
    else if (strcmp(cmd, "MOTOR_OFF") == 0) 
    {
        command = CMD_MOTOR_OFF;
    }   
    else if (strcmp(cmd, "MOTOR_FORWARD") == 0) 
    {
        command = CMD_MOTOR_FORWARD;
    }
    else if (strcmp(cmd, "MOTOR_REVERSE") == 0) 
    {
        command = CMD_MOTOR_REVERSE;
    }   
    
    // 调用回调函数
    if (control_callback != NULL) 
    {
        control_callback(command);
    } 
    else 
    {
        ESP_LOGI(TAG,"error:no register callback func\n");
    }
}

