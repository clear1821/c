#ifndef _MOTOR_CTRL_H_
#define _MOTOR_CTRL_H_

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

// 定义步进电机控制引脚 (根据实际连接修改)
#define MOTOR_A_GPIO    35
#define MOTOR_B_GPIO    36
#define MOTOR_C_GPIO    37
#define MOTOR_D_GPIO    38

// 宏定义控制电平
#define SET_Motor_A     gpio_set_level(MOTOR_A_GPIO, 1)
#define CLR_Motor_A     gpio_set_level(MOTOR_A_GPIO, 0)
#define SET_Motor_B     gpio_set_level(MOTOR_B_GPIO, 1)
#define CLR_Motor_B     gpio_set_level(MOTOR_B_GPIO, 0)
#define SET_Motor_C     gpio_set_level(MOTOR_C_GPIO, 1)
#define CLR_Motor_C     gpio_set_level(MOTOR_C_GPIO, 0)
#define SET_Motor_D     gpio_set_level(MOTOR_D_GPIO, 1)
#define CLR_Motor_D     gpio_set_level(MOTOR_D_GPIO, 0)

// 电机方向枚举
typedef enum {
    FORWARD_STATE = 0,    // 正转
    REVERSE_STATE = 1     // 反转
} MotorDirection;

// 电机控制结构体
typedef struct {
    MotorDirection Direction;  // 转动方向
    uint8_t Position;          // 当前位置 (0-3)
    uint16_t StepDelay;        // 步进延迟(ms)
    uint8_t IsRunning;         // 运行状态
} UnipolarMotor_t;

void Motor_GPIO_Init(void);
void Motor_Set_Direction(MotorDirection dir);
MotorDirection Motor_Get_Direction(void);
uint8_t Motor_Get_Status(void); 
void Motor_Set_Speed(uint16_t delay_ms);
void Motor_Start(void);
void Motor_Stop(void);
void Auto_Feed(uint8_t Feed_Amount);
void Motor_Control_Task(void *pvParameters);
#endif