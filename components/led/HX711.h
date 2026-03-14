/******************************************************************************
// HX711.h      电子秤头文件
//           电子秤跟ESP32-S3接线
//              GND   电源地
//              VCC   3.3v电源
//              SCL   接GPIO15（SCL）
//              DOUT   接GPIO16（DOUT）
*******************************************************************************/
#ifndef __HX711_H
#define __HX711_H

#include <stdint.h>

// 引脚定义
#define HX711_SCK_PIN     15    // GPIO15
#define HX711_DOUT_PIN    16   // GPIO16

// 变量声明
extern uint32_t HX711_Buffer;
extern uint32_t Weight_Maopi;
extern int32_t Weight_Shiwu;
extern uint8_t Flag_Error;

// 校准参数 - 需要根据实际传感器调整
#define GapValue 106.5f

// 函数声明
void Init_HX711pin(void);
uint32_t HX711_Read(void);
void Get_Maopi(void);
void Get_Weight(void);
void HX711_DelayUs(uint32_t us);
int32_t get_Weight(void);
#endif