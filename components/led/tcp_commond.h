#ifndef _TCP_COMMAND_H
#define _TCP_COMMAND_H

// 手机APP指令枚举（只保留基础功能）
typedef enum {
    CMD_UNKNOWN = 0,    // 未知指令
    CMD_RED_ON,         // 开红灯
    CMD_RED_OFF,        // 关红灯
    CMD_MOTOR_ON,       // 开电机
    CMD_MOTOR_OFF,      // 关电机
    CMD_MOTOR_FORWARD,   // 电机正转
    CMD_MOTOR_REVERSE,  // 电机反转
    CMD_LED_STATUS,     // 获取LED状态
    CMD_TEST_CONNECTION // 测试连接
} tcp_command_t;

// 回调函数类型
typedef void (*callback_t)(tcp_command_t cmd);

// 简单指令处理函数
void process_command(const char* data);
void register_callback(callback_t cb);

#endif