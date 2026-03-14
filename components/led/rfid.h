#ifndef __MFRC522_H
#define __MFRC522_H
//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//  功能描述   : MFRC522射频模块h文件
/******************************************************************************
//本程序适用与ESP32-S3
//              GND   电源地
//              VCC   3.3v电源(不能是5V)
//              SCL   接GPIO10（SCL）
//              SDA   接GPIO9（片选）
//              MOSI  接GPIO11
//              MISO  接GPIO12
//              RST   接GPIO14
*******************************************************************************/
#include <stdint.h>
#include <stdbool.h>

// 引脚定义 - 根据你的ESP32-S3开发板接线修改
#define RC522_PIN_CS     9    // SDA/SS引脚
#define RC522_PIN_SCK    10    // SCK时钟引脚
#define RC522_PIN_MOSI   11    // MOSI数据输出
#define RC522_PIN_MISO   12    // MISO数据输入
#define RC522_PIN_RST    14     // 复位引脚


// GPIO操作宏
#define CS_LOW()   gpio_set_level(RC522_PIN_CS, 0)
#define CS_HIGH()  gpio_set_level(RC522_PIN_CS, 1)
#define SCK_LOW()  gpio_set_level(RC522_PIN_SCK, 0)
#define SCK_HIGH() gpio_set_level(RC522_PIN_SCK, 1)
#define MOSI_LOW() gpio_set_level(RC522_PIN_MOSI, 0)
#define MOSI_HIGH() gpio_set_level(RC522_PIN_MOSI, 1)
#define MISO_READ() gpio_get_level(RC522_PIN_MISO)

#define RST_LOW()  gpio_set_level(RC522_PIN_RST, 0)
#define RST_HIGH() gpio_set_level(RC522_PIN_RST, 1)

// 延时宏
#define RC522_DELAY() delay_us(2)

// RC522寄存器地址
#define CommandReg    0x01
#define ComIrqReg     0x04
#define ErrorReg      0x06
#define FIFODataReg   0x09
#define FIFOLevelReg  0x0A
#define ControlReg    0x0C
#define BitFramingReg 0x0D
#define ModeReg       0x11
#define TxControlReg  0x14
#define TModeReg      0x2A
#define TPrescalerReg 0x2B
#define TReloadRegL   0x2D
#define TxAutoReg     0x15

// 命令字
#define PCD_IDLE      0x00
#define PCD_TRANSCEIVE 0x0C
#define PICC_REQIDL   0x26
#define PICC_ANTICOLL1 0x93
#define PICC_HALT     0x50

// 函数状态码
typedef enum {
    RC522_OK = 0,
    RC522_NO_CARD,
    RC522_ERROR
} rc522_status_t;

// 宠物枚举类型
typedef enum {
    PET_UNKNOWN = 0,   // 未知宠物
    PET_CAT,           // 小猫
    PET_DOG,           // 小狗
    PET_FROG,          // 小蛤蟆   
    // 可以继续添加更多宠物...
    PET_COUNT          // 宠物总数（自动计算）
} pet_type_t;

// 回调函数类型
typedef void (*rfid_callback_t)(pet_type_t pet);

// 初始化函数
rc522_status_t rc522_init(void);

// 读取卡片UID
rc522_status_t rc522_read_uid(uint8_t *uid, uint8_t *uid_len);
void rfid_detect(void);
void pet_callback(pet_type_t pet);
void register_callback_rfid(rfid_callback_t cb) ;
uint8_t * get_rfid_uid();
uint8_t get_rfid_uid_len();
rc522_status_t get_rfid_status();

// 延时函数（需要在main中实现）
void delay_ms(uint32_t ms);
void delay_us(uint32_t us);

#endif
