#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "sdkconfig.h"
#include "led.h"


/* Use project configuration menu (idf.py menuconfig) to choose the GPIO to blink,
   or you can edit the following line and set a number here.
*/
#define BLINK_GPIO CONFIG_BLINK_GPIO

const char *TAG = "example";
static led_strip_t *pStrip_a;

#ifdef CONFIG_BLINK_LED_RMT

void blink_led(void)
{
    /* If the addressable LED is enabled */
    if (s_led_state) {
        /* Set the LED pixel using RGB from 0 (0%) to 255 (100%) for each color */
        pStrip_a->set_pixel(pStrip_a, 0, 0, 25, 0);
        /* Refresh the strip to send data */
        pStrip_a->refresh(pStrip_a, 100);
    } else {
        /* Set all LED off to clear all pixels */
        pStrip_a->clear(pStrip_a, 50);
    }
}

void configure_led(void)
{
    ESP_LOGI(TAG, "Example configured to blink addressable LED!");
    /* LED strip initialization with the GPIO and pixels number*/
    pStrip_a = led_strip_init(CONFIG_BLINK_LED_RMT_CHANNEL, BLINK_GPIO, 1);
    /* Set all LED off to clear all pixels */
    pStrip_a->clear(pStrip_a, 50);
}

void led_red(void)
{
    pStrip_a->set_pixel(pStrip_a, 0, 25, 0, 0);    //ºì  -  ÂÌ  -  À¶
    pStrip_a->refresh(pStrip_a, 100);
    ESP_LOGI(TAG," red on\r\n");
}

void led_green(void)
{
    pStrip_a->set_pixel(pStrip_a, 0, 0, 25, 0);    //ºì  -  ÂÌ  -  À¶
    pStrip_a->refresh(pStrip_a, 100);
    ESP_LOGI(TAG," green on\r\n");
}

void led_blue(void)
{
    pStrip_a->set_pixel(pStrip_a, 0, 0, 0, 25);    //ºì  -  ÂÌ  -  À¶
    pStrip_a->refresh(pStrip_a, 100);
    ESP_LOGI(TAG," blue on\r\n");
}

void led_off(void)
{
    pStrip_a->clear(pStrip_a, 50);
    ESP_LOGI(TAG," led off\r\n");
}

#elif CONFIG_BLINK_LED_GPIO

void blink_led(void)
{
    /* Set the GPIO level according to the state (LOW or HIGH)*/
    gpio_set_level(BLINK_GPIO, s_led_state);
}

void configure_led(void)
{
    ESP_LOGI(TAG, "Example configured to blink GPIO LED!");
    gpio_reset_pin(BLINK_GPIO);
    /* Set the GPIO as a push/pull output */
    gpio_set_direction(BLINK_GPIO, GPIO_MODE_OUTPUT);
}

#endif
