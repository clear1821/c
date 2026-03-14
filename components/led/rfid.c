#include "rfid.h"
#include "driver/spi_master.h"
#include "esp_log.h"
#include <string.h>
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"   // FreeRTOS核心头文件
#include "freertos/task.h"       // 包含vTaskDelay等任务函数
#include "esp_task_wdt.h"

#define TAG "RFID"
//指定UID
uint8_t pag_uid[3][4] =
{
                        {0xF5, 0x95, 0x25, 0x07},      //小猫
                        {0xBB, 0xFB, 0x01, 0x07},      //小狗
                        {0x01, 0x02, 0x03, 0x04}       //小蛤蟆
};

// 获取数组维度的宏
#define PAGE_UID_ROWS (sizeof(pag_uid) / sizeof(pag_uid[0]))      // 行数：3
#define PAGE_UID_COLS (sizeof(pag_uid[0]) / sizeof(pag_uid[0][0])) // 列数：4

// 全局回调函数
static rfid_callback_t control_callback = NULL;
uint8_t uid[10];
uint8_t uid_len;

// 注册回调函数
void register_callback_rfid(rfid_callback_t cb) 
{
    control_callback = cb;
    ESP_LOGI(TAG,"rfid_callback func register success!");
}

void delay_us(uint32_t us) 
{
    uint32_t start = esp_timer_get_time();
    while (esp_timer_get_time() - start < us);
}

// GPIO初始化
static void rc522_gpio_init(void)
{
    // 配置CS引脚为输出
    gpio_reset_pin(RC522_PIN_CS);
    gpio_set_direction(RC522_PIN_CS, GPIO_MODE_OUTPUT);
    
    // 配置SCK引脚为输出
    gpio_reset_pin(RC522_PIN_SCK);
    gpio_set_direction(RC522_PIN_SCK, GPIO_MODE_OUTPUT);
    
    // 配置MOSI引脚为输出
    gpio_reset_pin(RC522_PIN_MOSI);
    gpio_set_direction(RC522_PIN_MOSI, GPIO_MODE_OUTPUT);
    
    // 配置MISO引脚为输入
    gpio_reset_pin(RC522_PIN_MISO);
    gpio_set_direction(RC522_PIN_MISO, GPIO_MODE_INPUT);
    gpio_set_pull_mode(RC522_PIN_MISO, GPIO_PULLUP_ONLY);
    
    // 配置RST引脚为输出
    gpio_reset_pin(RC522_PIN_RST);
    gpio_set_direction(RC522_PIN_RST, GPIO_MODE_OUTPUT);
    
    // 初始状态
    CS_HIGH();
    SCK_LOW();
    RST_HIGH();
}

// SPI写一个字节
static void rc522_write_byte(uint8_t data)
{
    for(uint8_t i = 0; i < 8; i++) {
        if(data & 0x80) {
            MOSI_HIGH();
        } else {
            MOSI_LOW();
        }
        data <<= 1;
        
        RC522_DELAY();
        SCK_HIGH();
        RC522_DELAY();
        SCK_LOW();
        RC522_DELAY();
    }
}

// SPI读一个字节
static uint8_t rc522_read_byte(void)
{
    uint8_t data = 0;
    
    for(uint8_t i = 0; i < 8; i++) {
        data <<= 1;
        RC522_DELAY();
        SCK_HIGH();
        RC522_DELAY();
        if(MISO_READ()) {
            data |= 0x01;
        }
        SCK_LOW();
        RC522_DELAY();
    }
    
    return data;
}

// 写寄存器
static void rc522_write_reg(uint8_t addr, uint8_t value)
{
    CS_LOW();
    rc522_write_byte((addr << 1) & 0x7E);  // 地址，bit7=0表示写
    rc522_write_byte(value);
    CS_HIGH();
}

// 读寄存器
static uint8_t rc522_read_reg(uint8_t addr)
{
    uint8_t value;
    
    CS_LOW();
    rc522_write_byte(((addr << 1) & 0x7E) | 0x80);  // 地址，bit7=1表示读
    value = rc522_read_byte();
    CS_HIGH();
    
    return value;
}

// 清寄存器位
static void rc522_clear_bitmask(uint8_t reg, uint8_t mask)
{
    uint8_t tmp = rc522_read_reg(reg);
    rc522_write_reg(reg, tmp & ~mask);
}

// 置寄存器位
static void rc522_set_bitmask(uint8_t reg, uint8_t mask)
{
    uint8_t tmp = rc522_read_reg(reg);
    rc522_write_reg(reg, tmp | mask);
}

// 开启天线
static void rc522_antenna_on(void)
{
    uint8_t value = rc522_read_reg(TxControlReg);
    if(!(value & 0x03)) {
        rc522_set_bitmask(TxControlReg, 0x03);
    }
}

// RC522初始化
rc522_status_t rc522_init(void)
{
    // 初始化GPIO
    rc522_gpio_init();
    
    // 硬件复位
    RST_LOW();
    delay_us(10);
    RST_HIGH();
    delay_us(10);
    
    // 软复位
    rc522_write_reg(CommandReg, 0x0F);
    delay_us(50);
    
    // 等待复位完成
    uint8_t timeout = 20;
    while((rc522_read_reg(CommandReg) & 0x10) && timeout > 0) {
        delay_us(10);
        timeout--;
    }
    
    if(timeout == 0) {
        return RC522_ERROR;
    }
    
    // 配置寄存器
    rc522_write_reg(TModeReg, 0x8D);
    rc522_write_reg(TPrescalerReg, 0x3E);
    rc522_write_reg(TReloadRegL, 30);
    rc522_write_reg(TxAutoReg, 0x40);
    rc522_write_reg(ModeReg, 0x3D);
    
    // 开启天线
    rc522_antenna_on();
    
    return RC522_OK;
}

// 寻卡
static rc522_status_t rc522_request(void)
{
    rc522_status_t status;
    uint8_t tag_type[2];
    
    rc522_clear_bitmask(0x08, 0x08);  // Status2Reg
    rc522_write_reg(BitFramingReg, 0x07);
    rc522_set_bitmask(TxControlReg, 0x03);
    
    uint8_t cmd = PICC_REQIDL;
    rc522_write_reg(CommandReg, PCD_IDLE);
    
    // 写入FIFO
    rc522_set_bitmask(FIFOLevelReg, 0x80);
    rc522_write_reg(FIFODataReg, cmd);
    
    // 执行命令
    rc522_write_reg(CommandReg, PCD_TRANSCEIVE);
    rc522_set_bitmask(BitFramingReg, 0x80);
    
    // 等待完成
    uint16_t i = 2000;
    uint8_t n;
    do {
        n = rc522_read_reg(ComIrqReg);
        i--;
    } while((i > 0) && !(n & 0x01));
    
    rc522_clear_bitmask(BitFramingReg, 0x80);
    
    if(i > 0 && !(rc522_read_reg(ErrorReg) & 0x1B)) {
        status = RC522_OK;
        uint8_t bits = rc522_read_reg(ControlReg) & 0x07;
        if(bits) {
            tag_type[0] = rc522_read_reg(FIFODataReg);
            tag_type[1] = rc522_read_reg(FIFODataReg);
        }
    } else {
        status = RC522_NO_CARD;
    }
    
    rc522_write_reg(CommandReg, PCD_IDLE);
    return status;
}

// 防冲突获取UID
static rc522_status_t rc522_anticoll(uint8_t *uid, uint8_t *uid_len)
{
    rc522_status_t status;
    uint8_t ser_num[5];
    uint8_t ser_num_check = 0;
    
    rc522_clear_bitmask(0x08, 0x08);  // Status2Reg
    rc522_write_reg(BitFramingReg, 0x00);
    rc522_clear_bitmask(0x0E, 0x80);  // CollReg
    
    uint8_t cmd[2] = {PICC_ANTICOLL1, 0x20};
    rc522_write_reg(CommandReg, PCD_IDLE);
    
    // 写入FIFO
    rc522_set_bitmask(FIFOLevelReg, 0x80);
    rc522_write_reg(FIFODataReg, cmd[0]);
    rc522_write_reg(FIFODataReg, cmd[1]);
    
    // 执行命令
    rc522_write_reg(CommandReg, PCD_TRANSCEIVE);
    rc522_set_bitmask(BitFramingReg, 0x80);
    
    // 等待完成
    uint16_t i = 2000;
    uint8_t n;
    do {
        n = rc522_read_reg(ComIrqReg);
        i--;
    } while((i > 0) && !(n & 0x01));
    
    rc522_clear_bitmask(BitFramingReg, 0x80);
    
    if(i > 0 && !(rc522_read_reg(ErrorReg) & 0x1B)) {
        // 读取UID
        uint8_t fifo_len = rc522_read_reg(FIFOLevelReg);
        for(uint8_t j = 0; j < fifo_len; j++) {
            ser_num[j] = rc522_read_reg(FIFODataReg);
        }
        
        // 验证校验位
        if(fifo_len >= 5) {
            for(uint8_t j = 0; j < 4; j++) {
                uid[j] = ser_num[j];
                ser_num_check ^= ser_num[j];
            }
            
            if(ser_num_check == ser_num[4]) {
                *uid_len = 4;
                status = RC522_OK;
            } else {
                status = RC522_ERROR;
            }
        } else {
            status = RC522_ERROR;
        }
    } else {
        status = RC522_ERROR;
    }
    
    rc522_set_bitmask(0x0E, 0x80);  // CollReg
    rc522_write_reg(CommandReg, PCD_IDLE);
    return status;
}

// 卡片休眠
static void rc522_halt(void)
{
    uint8_t cmd[4] = {PICC_HALT, 0, 0, 0};
    
    // 计算CRC（简化处理，直接发送0）
    rc522_write_reg(CommandReg, PCD_IDLE);
    rc522_set_bitmask(FIFOLevelReg, 0x80);
    rc522_write_reg(FIFODataReg, cmd[0]);
    rc522_write_reg(FIFODataReg, cmd[1]);
    
    rc522_write_reg(CommandReg, PCD_TRANSCEIVE);
    rc522_set_bitmask(BitFramingReg, 0x80);
    
    delay_us(100);
    rc522_clear_bitmask(BitFramingReg, 0x80);
    rc522_write_reg(CommandReg, PCD_IDLE);
}

// 比较两个UID是否相同
//uid1:设定身份ID
//uid2:检测到卡UID
static bool compare_uid(const uint8_t *uid1, const uint8_t *uid2, uint8_t len) 
{
    for(uint8_t i = 0; i < len; i++) 
    {
        if(uid1[i] != uid2[i]) 
        {
            return false;
        }
    }
    return true;
}

//根据不同身份，触发不同喂食机制
void rc522_loop(uint8_t uid[10])
{
    uint8_t i = 0;
    pet_type_t pet = 0;
    for(; i < PAGE_UID_ROWS; i++)
    {
        if(true == compare_uid(pag_uid[i],uid,PAGE_UID_COLS))
        {
            break;
        }
    }
    switch(i)
    {
        case 0: pet = PET_CAT; break;
        case 1: pet = PET_DOG; break;
        case 2: pet = PET_FROG; break;
        default:pet = PET_UNKNOWN;break;
    }
    
    //执行回调函数
    control_callback(pet);
}


// 主函数：读取UID
rc522_status_t rc522_read_uid(uint8_t *uid, uint8_t *uid_len)
{
    // 寻卡
    rc522_status_t status = rc522_request();
    if(status != RC522_OK) {
        return status;
    }
    
    // 防冲突获取UID
    status = rc522_anticoll(uid, uid_len);
    
    // 让卡片休眠
    rc522_halt();
    
    return status;
}

void rfid_detect(void) 
{
    printf("ESP32-S3 RFID Reader (Simple Version)\n");
    
    // 初始化RC522
    rc522_status_t status = rc522_init();
    if(status != RC522_OK) {
        printf("RC522 initialization failed!\n");
        //continue;
    }
    
    printf("RC522 initialized successfully.\n");
    printf("Waiting for card...\n\n");
    

    
    while(1) 
    {
        // 读取UID
        status = rc522_read_uid(uid, &uid_len);
        
        if(status == RC522_OK) {
            printf("Card detected! UID: ");
            for(int i = 0; i < uid_len; i++) {
                printf("%02X ", uid[i]);
            }

            //根据卡片UID，执行不同任务
            rc522_loop(uid);
            
            // 等待卡片移开
            delay_ms(1000);          
        } else if(status == RC522_NO_CARD) {
            // 没有卡片，短暂延时
            delay_ms(100);
            
        } else {
            printf("Error reading card\n");
            delay_ms(500);
        }
        // 定期喂看门狗（防止超时）
        esp_task_wdt_reset();
    }
}

//获取RFID卡片UID   
uint8_t * get_rfid_uid()
{  
    return uid; 
}

//获取RFID卡片UID长度
uint8_t get_rfid_uid_len()
{  
    return uid_len; 
}

//获取RFID卡片识别状态
rc522_status_t get_rfid_status()
{  
    rc522_status_t status = rc522_read_uid(uid, &uid_len);
    return status; 
}
