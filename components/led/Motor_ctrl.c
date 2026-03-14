#include "Motor_ctrl.h"
#include "esp_task_wdt.h"

// 全局电机控制变量
UnipolarMotor_t Unipolar_Step_Motor = 
{
    .Direction = REVERSE_STATE,
    .Position = 0,
    .StepDelay = 10,
    .IsRunning = 0
};

// 错误处理函数
void Error_Handler(void) 
{
    // 停止所有电机输出
    CLR_Motor_A;
    CLR_Motor_B;
    CLR_Motor_C;
    CLR_Motor_D;
    printf("Motor Error: Stopping motor\n");
}

// 初始化GPIO
void Motor_GPIO_Init(void) 
{
    gpio_config_t io_conf = 
    {
        .pin_bit_mask = (1ULL << MOTOR_A_GPIO) | 
                        (1ULL << MOTOR_B_GPIO) | 
                        (1ULL << MOTOR_C_GPIO) | 
                        (1ULL << MOTOR_D_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    
    gpio_config(&io_conf);
    
    // 初始状态全部置低
    CLR_Motor_A;
    CLR_Motor_B;
    CLR_Motor_C;
    CLR_Motor_D;
    
    printf("Motor GPIO Initialized\n");
}

// 执行一步操作
void Motor_Step(void) 
{
    if (Unipolar_Step_Motor.Direction == FORWARD_STATE) {
        // 正向步进 A - D - C - B
        switch(Unipolar_Step_Motor.Position) {
            case 0: SET_Motor_A; CLR_Motor_B; CLR_Motor_C; CLR_Motor_D; break;
            case 1: CLR_Motor_A; CLR_Motor_B; CLR_Motor_C; SET_Motor_D; break;
            case 2: CLR_Motor_A; CLR_Motor_B; SET_Motor_C; CLR_Motor_D; break;
            case 3: CLR_Motor_A; SET_Motor_B; CLR_Motor_C; CLR_Motor_D; break;
            default: Error_Handler(); return;
        }
    } else {
        // 反向步进 A - B - C - D
        switch(Unipolar_Step_Motor.Position) {
            case 0: SET_Motor_A; CLR_Motor_B; CLR_Motor_C; CLR_Motor_D; break;
            case 1: CLR_Motor_A; SET_Motor_B; CLR_Motor_C; CLR_Motor_D; break;
            case 2: CLR_Motor_A; CLR_Motor_B; SET_Motor_C; CLR_Motor_D; break;
            case 3: CLR_Motor_A; CLR_Motor_B; CLR_Motor_C; SET_Motor_D; break;
            default: Error_Handler(); return;
        }
    }
    
    // 更新位置信息
    if ((++Unipolar_Step_Motor.Position) == 4) {
        Unipolar_Step_Motor.Position = 0;
    }
}

// 设置电机方向
void Motor_Set_Direction(MotorDirection dir) 
{
    Unipolar_Step_Motor.Direction = dir;
    printf("Direction set to: %s\n", 
           dir == FORWARD_STATE ? "Forward" : "Reverse");
}

// 设置步进速度
void Motor_Set_Speed(uint16_t delay_ms) 
{
    if (delay_ms > 0 && delay_ms < 1000) 
    {
        Unipolar_Step_Motor.StepDelay = delay_ms;
        printf("Speed set to: %d ms/step\n", delay_ms);
    }
}

// 启动电机
void Motor_Start(void) 
{
    Unipolar_Step_Motor.IsRunning = 1;
    printf("Motor Started\n");
}

void Auto_Feed(uint8_t Feed_Amount)
{
    if(0 == Unipolar_Step_Motor.IsRunning)
    {
        for(uint8_t i=0;i<10*Feed_Amount;i++)
        {
            printf("Feed_Amount: %d\n", Feed_Amount);
            Motor_Step();
            vTaskDelay(pdMS_TO_TICKS(Unipolar_Step_Motor.StepDelay));
        }
    }
}

// 停止电机
void Motor_Stop(void) 
{
    Unipolar_Step_Motor.IsRunning = 0;
    CLR_Motor_A;
    CLR_Motor_B;
    CLR_Motor_C;
    CLR_Motor_D;
    printf("Motor Stopped\n");
}

// 获取电机状态
uint8_t Motor_Get_Status(void) 
{
    return Unipolar_Step_Motor.IsRunning;
}

// 获取电机方向
MotorDirection Motor_Get_Direction(void) 
{
    return Unipolar_Step_Motor.Direction;
}
// 电机控制任务
void Motor_Control_Task(void *pvParameters) 
{
    while (1) 
    {
        if (Unipolar_Step_Motor.IsRunning) 
        {
            Motor_Step();
            vTaskDelay(pdMS_TO_TICKS(Unipolar_Step_Motor.StepDelay));
            // 关键：定期让出CPU给低优先级任务
            if (Unipolar_Step_Motor.StepDelay < 10) {  // 如果速度很快
                taskYIELD();  // 主动让出CPU
            }
        } 
        else 
        {
            vTaskDelay(pdMS_TO_TICKS(100)); // 不运行时等待100ms
        }

        // 定期喂任务看门狗
        esp_task_wdt_reset();
    }
}
