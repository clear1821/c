#ifndef _LED_H_
#define _LED_H_

#include <stdint.h>
#include "led_strip.h"  

extern uint8_t s_led_state;
void blink_led(void);
void configure_led(void);

void led_red(void);
void led_green(void);
void led_blue(void);
void led_off(void);


#endif