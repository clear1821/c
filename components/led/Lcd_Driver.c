//////////////////////////////////////////////////////////////////////////////////	 
//本程序只供学习使用，未经作者许可，不得用于其它任何用途
//  功能描述   : 1.44寸LCD
/******************************************************************************
//本程序适用与ESP32-S3
//              GND   电源地
//              VCC   3.3v电源
//              SCL   接GPIO1（SCL）
//              SDA   接GPIO2（SDA）
//              RES   接GPIO3
//              DC    接GPIO5
//              CS    接GPIO6 
//              BL   接GPIO8 
*******************************************************************************/
#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include <driver/adc.h>
#include "string.h"
#include "esp_log.h"
#include "Lcd_Driver.h"
#include "Font.h"

const int hz16_num = sizeof(hz16) / sizeof(hz16[0]);

// 毫秒级延时
void delay_ms(uint32_t ms) {
    vTaskDelay(ms / portTICK_PERIOD_MS);
}

//液晶IO初始化配置
void LCD_GPIO_Init(void)
{
	//SPI接口选择和设置为IO输入
    gpio_pad_select_gpio(LCD_SCL);
	gpio_pad_select_gpio(LCD_SDA);
	gpio_pad_select_gpio(LCD_CS);
	gpio_pad_select_gpio(LCD_LED);
	gpio_pad_select_gpio(LCD_DC);
	gpio_pad_select_gpio(LCD_RST);


    gpio_set_direction(LCD_SCL, GPIO_MODE_OUTPUT);
	gpio_set_direction(LCD_SDA, GPIO_MODE_OUTPUT);
	gpio_set_direction(LCD_CS, GPIO_MODE_OUTPUT);
	gpio_set_direction(LCD_LED, GPIO_MODE_OUTPUT);
	gpio_set_direction(LCD_DC, GPIO_MODE_OUTPUT);
	gpio_set_direction(LCD_RST, GPIO_MODE_OUTPUT);
}

//向SPI总线传输一个8位数据
void  SPI_WriteData(uint8_t Data)
{
	unsigned char i,j=0;
	for(i=8;i>0;i--)
	{
		if(Data&0x80)	
	  LCD_SDA_SET; //输出数据
      else LCD_SDA_CLR;
	   
      LCD_SCL_CLR;
      j++;j++;j--;j--;      
      LCD_SCL_SET;
      j++;j++;j--;j--;  
      Data<<=1; 
	}
}

//向液晶屏写一个8位指令
void Lcd_WriteIndex(uint8_t Index)
{
   //SPI 写命令时序开始
   LCD_CS_CLR;
   LCD_DC_CLR;
	 SPI_WriteData(Index);
   LCD_CS_SET;
}

//向液晶屏写一个8位数据
void Lcd_WriteData(uint8_t Data)
{
   LCD_CS_CLR;
   LCD_DC_SET;
   SPI_WriteData(Data);
   LCD_CS_SET; 
}
//向液晶屏写一个16位数据
void LCD_WriteData_16Bit(uint16_t Data)
{
   LCD_CS_CLR;
   LCD_DC_SET;
	 SPI_WriteData(Data>>8); 	//写入高8位数据
	 SPI_WriteData(Data); 			//写入低8位数据
   LCD_CS_SET; 
}

void Lcd_WriteReg(uint8_t Index,uint8_t Data)
{
	Lcd_WriteIndex(Index);
  Lcd_WriteData(Data);
}

void Lcd_Reset(void)
{
	LCD_RST_CLR;
	delay_ms(200);
	LCD_RST_SET;
	delay_ms(200);
}

// LCD初始化
void lcdInit(void)
{
    // 点亮屏幕背光
    LCD_GPIO_Init();
	LCD_LED_SET;//通过IO控制背光亮	
    // Sleep exit 发命令 0x01，LCD进行复位
    Lcd_Reset(); //Reset before LCD Init.
//    delay_ms(120);
    // Sleep exit
    Lcd_WriteIndex(0x11);
    delay_ms(120);
    // MX，MY，RGB mode
    Lcd_WriteIndex(0x36);
    Lcd_WriteData(0xC8);
    // 像素是16位
    Lcd_WriteIndex(0x3A);
    Lcd_WriteData(0x05);
    // 显示开关打开
    Lcd_WriteIndex(0x29);
}

/*************************************************
函数名：LCD_Set_Region
功能：设置lcd显示区域，在此区域写点数据自动换行
入口参数：xy起点和终点
返回值：无
*************************************************/
void Lcd_SetRegion(uint16_t x_start,uint16_t y_start,uint16_t x_end,uint16_t y_end)
{		
	Lcd_WriteIndex(0x2a);
	Lcd_WriteData(0x00);
	Lcd_WriteData(x_start);//Lcd_WriteData(x_start+2);
	Lcd_WriteData(0x00);
	Lcd_WriteData(x_end+2);

	Lcd_WriteIndex(0x2b);
	Lcd_WriteData(0x00);
	Lcd_WriteData(y_start+0);
	Lcd_WriteData(0x00);
	Lcd_WriteData(y_end+1);
	
	Lcd_WriteIndex(0x2c);

}

/*************************************************
函数名：LCD_Set_XY
功能：设置lcd显示起始点
入口参数：xy坐标
返回值：无
*************************************************/
void Lcd_SetXY(uint16_t x,uint16_t y)
{
  	Lcd_SetRegion(x,y,x,y);
}

	
/*************************************************
函数名：LCD_DrawPoint
功能：画一个点
入口参数：无
返回值：无
*************************************************/
void Gui_DrawPoint(uint16_t x,uint16_t y,uint16_t Data)
{
	Lcd_SetRegion(x,y,x+1,y+1);
	LCD_WriteData_16Bit(Data);

}    

/*****************************************
 函数功能：读TFT某一点的颜色                          
 出口参数：color  点颜色值                                 
******************************************/
unsigned int Lcd_ReadPoint(uint16_t x,uint16_t y)
{
  unsigned int Data = 0;
  Lcd_SetXY(x,y);

  //Lcd_ReadData();//丢掉无用字节
  //Data=Lcd_ReadData();
  Lcd_WriteData(Data);
  return Data;
}

/*************************************************
函数名：Lcd_Clear
功能：全屏清屏函数
入口参数：填充颜色COLOR
返回值：无
*************************************************/
void Lcd_Clear(uint16_t Color)               
{	
   unsigned int i,m;
   Lcd_SetRegion(0,0,X_MAX_PIXEL-1,Y_MAX_PIXEL-1);
   Lcd_WriteIndex(0x2C);
   for(i=0;i<X_MAX_PIXEL;i++)
    for(m=0;m<Y_MAX_PIXEL;m++)
    {	
	  	LCD_WriteData_16Bit(Color);
    }   
}
/**
 * @brief 画直线函数
 * @param x1: 起点X坐标
 * @param y1: 起点Y坐标
 * @param x2: 终点X坐标
 * @param y2: 终点Y坐标
 * @param color: 线条颜色
 */
void Gui_DrawLine(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2, uint16_t color)
{
    int dx = x2 - x1;
    int dy = y2 - y1;
    int sx, sy;
    
    // 计算方向，确保当dx或dy为0时，对应的方向也为0
    sx = (dx > 0) ? 1 : (dx < 0) ? -1 : 0;
    sy = (dy > 0) ? 1 : (dy < 0) ? -1 : 0;
    
    dx = dx > 0 ? dx : -dx;
    dy = dy > 0 ? dy : -dy;
    int err = dx - dy;
    int e2;
 
    while (1)
    {
        // 绘制当前点
        Gui_DrawPoint(x1, y1, color);
 
        // 到达终点，退出循环
        if (x1 == x2 && y1 == y2)
            break;
 
        e2 = 2 * err;
 
        // X方向移动
        if (e2 > -dy)
        {
            err -= dy;
            x1 += sx;
        }
 
        // Y方向移动
        if (e2 < dx)
        {
            err += dx;
            y1 += sy;
        }
    }
}
 
/**
 * @brief 清屏指定行函数
 * @param line_num: 行号（从0开始）
 * @param color: 填充颜色
 * @note 一行高度为16像素
 */
void Lcd_ClearLine(uint16_t line_num, uint16_t color)
{
    uint16_t y_start, y_end;
    uint16_t i, j;
 
    // 计算行的Y坐标范围
    y_start = line_num * 16;
    y_end = y_start + 15;
 
    // 设置显示区域
    Lcd_SetRegion(0, y_start, X_MAX_PIXEL - 1, y_end);
 
    // 填充颜色
    Lcd_WriteIndex(0x2C);
    for (i = 0; i < X_MAX_PIXEL; i++)
    {
        for (j = 0; j < 16; j++)
        {
            LCD_WriteData_16Bit(color);
        }
    }
}
/**
 * @brief 显示GBK16字体（16x16汉字，8x16 ASCII）
 * @param x: 起始X坐标
 * @param y: 起始Y坐标
 * @param fc: 前景色（字体颜色）
 * @param bc: 背景色
 * @param s: 要显示的字符串指针（GBK编码）
 */
void Gui_DrawFont_GBK16(uint16_t x, uint16_t y, uint16_t fc, uint16_t bc, uint8_t *s)
{
    unsigned char i, j;
    unsigned short k, x0;
    x0 = x;  // 保存起始X坐标，用于换行时复位

    while (*s) 
    {    
        // 处理ASCII字符（单字节，最高位为0）
        if ((*s) < 0x80) 
        {
            k = *s;
            
            // 处理换行符（ASCII 13 = 回车）
            if (k == 13) 
            {
                x = x0;      // X坐标回到起始位置
                y += 16;     // Y坐标下移一行
                s++;         // 移动到下一个字符
                continue;    // 继续处理下一个字符
            }
            
            // 处理可打印ASCII字符
            if (k > 32) 
            {
                k -= 32;    // ASCII码转换为字库索引（从空格开始）
            } 
            else 
            {
                k = 0;      // 不可打印字符显示为空格
            }
            
            // 绘制8x16 ASCII字符
            for (i = 0; i < 16; i++) 
            {
                for (j = 0; j < 8; j++) 
                {
                    // 判断像素点是否需要绘制
                    if (asc16[k * 16 + i] & (0x80 >> j)) 
                    {
                        Gui_DrawPoint(x + j, y + i, fc);    // 绘制前景色
                    }
                    else 
                    {
                        // 如果前景色和背景色不同，绘制背景色
                        if (fc != bc) 
                        {
                            Gui_DrawPoint(x + j, y + i, bc);
                        }
                    }
                }
            }
            x += 8;     // 移动X坐标到下一个字符位置
            s++;        // 移动到下一个字符
        }
        // 处理GBK中文字符（双字节，最高位为1）
        else 
        {
            bool char_found = false;  // 标记是否找到对应的汉字
            
            // 在字库中查找对应的汉字
            for (k = 0; k < hz16_num; k++) 
            {
                // 比较GBK编码
                if ((hz16[k].Index[0] == *(s)) && (hz16[k].Index[1] == *(s + 1)))
                { 
                    char_found = true;
                    
                    // 绘制16x16汉字
                    for (i = 0; i < 16; i++) 
                    {
                        // 绘制左半部分（8像素）
                        for (j = 0; j < 8; j++) 
                        {
                            if (hz16[k].Msk[i * 2] & (0x80 >> j)) 
                            {
                                Gui_DrawPoint(x + j, y + i, fc);
                            }
                            else 
                            {
                                if (fc != bc) 
                                {
                                    Gui_DrawPoint(x + j, y + i, bc);
                                }
                            }
                        }
                        
                        // 绘制右半部分（8像素）
                        for (j = 0; j < 8; j++) 
                        {
                            if (hz16[k].Msk[i * 2 + 1] & (0x80 >> j)) 
                            {
                                Gui_DrawPoint(x + j + 8, y + i, fc);
                            }
                            else 
                            {
                                if (fc != bc) 
                                {
                                    Gui_DrawPoint(x + j + 8, y + i, bc);
                                }
                            }
                        }
                    }
                    break;  // 找到字符后退出查找循环
                }
            }
            
            // 如果找不到对应的汉字，显示空白位置
            if (!char_found) 
            {
                // 可以在这里绘制一个缺字符号或空白方块
                // 暂时只移动坐标
            }
            
            s += 2;    // 移动2个字节（GBK编码）
            x += 16;   // 移动X坐标到下一个字符位置（汉字宽度）
        }
    }
}

//初始界面
void Lcd_Init_Interface(void)
{
    uint8_t hz[] = "宠物饮食管理系统";
    uint8_t weight_str[] = "剩余食量：";
    uint8_t jinshi[] = "正在进食";
    uint8_t feed[] = "喂食量";

    Lcd_Clear(GREEN); 
	Gui_DrawFont_GBK16(1,16,BLACK,GREEN,hz);
    // 绘制横线
    Gui_DrawLine(0, 33, 127, 34, BLACK);
}

//参数配置界面
void Lcd_Config_Interface(uint32_t Amount0,uint32_t Amount1,uint32_t Amount2)
{
    uint8_t hz[] = "喂食量配置";
    uint8_t pet[] = "动物";
    uint8_t feed_str[] = "喂食量";
    uint8_t pet1[]= "阿柴";
    uint8_t pet2[]= "土松";
    uint8_t pet3[]= "虽然";
    uint8_t str0[5] = "";
    uint8_t str1[5] = "";
    uint8_t str2[5] = "";

    sprintf((char *)str0, "%02dg", Amount0);
    sprintf((char *)str1, "%02dg", Amount1);
    sprintf((char *)str2, "%02dg", Amount2);    

    Lcd_Clear(GREEN); 

    Gui_DrawFont_GBK16(25,16,BLACK,GREEN,hz);
    Gui_DrawFont_GBK16(16,48,BLACK,GREEN,pet);
    Gui_DrawFont_GBK16(80,48,BLACK,GREEN,feed_str);
    Gui_DrawLine(0, 63, 127, 64, BLACK);

    Gui_DrawFont_GBK16(16,67,BLACK,GREEN,pet1);
    Gui_DrawFont_GBK16(16,84,BLACK,GREEN,pet2);
    Gui_DrawFont_GBK16(16,100,BLACK,GREEN,pet3);

    Gui_DrawFont_GBK16(90,67,YELLOW,GREEN,str0);
    Gui_DrawFont_GBK16(90,84,YELLOW,GREEN,str1);
    Gui_DrawFont_GBK16(90,100,YELLOW,GREEN,str2);
}