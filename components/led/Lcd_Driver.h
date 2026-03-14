//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//  功能描述   : 1.44寸LCD
/******************************************************************************
//本程序适用与ESP32-S3
//              GND   电源地
//              VCC   3.3v电源
//              SCL   接GPIO1（SCL）
//              SDA   接GPIO2（SDA）
//              RES   接GPIO42
//              DC    接GPIO41
//              CS    接GPIO40 
//              BL   接GPIO39
*******************************************************************************/
#include <stdio.h>
#include <string.h>
#include "driver/gpio.h"

#define RED  	0xf800
#define GREEN	0x07e0
#define BLUE 	0x001f
#define WHITE	0xffff
#define BLACK	0x0000
#define YELLOW  0xFFE0
#define GRAY0   0xEF7D   	    //灰色0 3165 00110 001011 00101
#define GRAY1   0x8410      	//灰色1      00000 000000 00000
#define GRAY2   0x4208      	//灰色2  1111111111011111


#define LCD_SCL        	1	 //时钟线
#define LCD_SDA        	2	 //MOSI 数据线
#define LCD_CS        	40    //片选线

#define LCD_LED        	39    //背光灯
#define LCD_DC         	41	 //数据/指令选择线
#define LCD_RST     	42	 //复位线

#define SET 1   //拉高
#define CLR 0   //拉低

//液晶控制口置1操作语句宏定义
#define	LCD_SCL_SET  	gpio_set_level(LCD_SCL,SET)
#define	LCD_SDA_SET  	gpio_set_level(LCD_SDA,SET) 
#define	LCD_CS_SET  	gpio_set_level(LCD_CS,SET)

    
#define	LCD_LED_SET  	gpio_set_level(LCD_LED,SET) 
#define	LCD_DC_SET  	gpio_set_level(LCD_DC,SET) 
#define	LCD_RST_SET  	gpio_set_level(LCD_RST,SET)
//液晶控制口置0操作语句宏定义
#define	LCD_SCL_CLR  	gpio_set_level(LCD_SCL,CLR)
#define	LCD_SDA_CLR  	gpio_set_level(LCD_SDA,CLR)  
#define	LCD_CS_CLR  	gpio_set_level(LCD_CS,CLR)
    
#define	LCD_LED_CLR  	gpio_set_level(LCD_LED,CLR) 
#define	LCD_RST_CLR  	gpio_set_level(LCD_RST,CLR) 
#define	LCD_DC_CLR  	gpio_set_level(LCD_DC,CLR) 

#define X_MAX_PIXEL	        128
#define Y_MAX_PIXEL	        160
//#define LCD_DATAOUT(x) LCD_DATA->ODR=x; //数据输出
//#define LCD_DATAIN     LCD_DATA->IDR;   //数据输入

#if 0
#define LCD_WR_DATA(data){\
LCD_RS_SET;\
LCD_CS_CLR;\
LCD_DATAOUT(data);\
LCD_WR_CLR;\
LCD_WR_SET;\
LCD_CS_SET;\
} 
#endif


void LCD_GPIO_Init(void);
void lcdInit(void);
void Lcd_WriteIndex(uint8_t Index);
void Lcd_WriteData(uint8_t Data);
void Lcd_WriteReg(uint8_t Index,uint8_t Data);
uint16_t Lcd_ReadReg(uint8_t LCD_Reg);
void Lcd_Reset(void);
void Lcd_Clear(uint16_t Color);
void Lcd_SetXY(uint16_t x,uint16_t y);
void Gui_DrawPoint(uint16_t x,uint16_t y,uint16_t Data);
unsigned int Lcd_ReadPoint(uint16_t x,uint16_t y);
void Lcd_SetRegion(uint16_t x_start,uint16_t y_start,uint16_t x_end,uint16_t y_end);
void LCD_WriteData_16Bit(uint16_t Data);
void Gui_DrawFont_GBK16(uint16_t x, uint16_t y, uint16_t fc, uint16_t bc, uint8_t *s);
void Gui_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color);
void Lcd_ClearLine(uint16_t line_num, uint16_t color);
void Lcd_Init_Interface(void);
void Lcd_Config_Interface(uint32_t Amount0,uint32_t Amount1,uint32_t Amount2);
