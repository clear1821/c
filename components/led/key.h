#ifndef _KEY_H_
#define _KEY_H_

//定义按键的IO口
#define KEY1_IO      5
#define KEY2_IO      6
#define KEY3_IO      7
#define KEY4_IO      46

extern uint8_t led_index;
// 系统模式枚举定义
typedef enum {
    SYSTEM_MODE_IDLE = 0,       // 空闲/初始模式
    SYSTEM_MODE_NORMAL = 1,     // 正常运行模式
    SYSTEM_MODE_CONFIG = 2      // 参数配置模式
} SystemMode_t;

int key_read_key1(void);
void initKey();
int key_read_any(void);
void key_task(void);

#endif