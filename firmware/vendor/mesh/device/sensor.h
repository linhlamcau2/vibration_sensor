#ifndef SENSOR_H_
#define SENSOR_H_
#include "../log_sys/log_sys.h"
#include "../user_utils/task.h"

#include "tl_common.h"
#include "proj/mcu/watchdog_i.h"
#include "vendor/common/user_config.h"
#include "proj_lib/rf_drv.h"
#include "proj_lib/pm.h"
#include "proj_lib/ble/blt_config.h"
#include "proj_lib/ble/ll/ll.h"
#include "proj_lib/sig_mesh/app_mesh.h"

#define BUTTON_PIN	    	GPIO_PD4
#define LED_GREEN_PIN       GPIO_PB7
#define LED_RED_PIN         GPIO_PB6
#define INT_SENSOR_PIN      GPIO_PC0

void init_gpio_in();
void init_gpio_out(u8 led_red_stt, u8 led_green_stt);
u8 is_button_active();
u8 is_button_pressed();
u8 is_button_keep();
u8 is_pin_int_sensor_active();
void set_led_green(u8 on);
void set_led_red(u8 on);
void set_blink_led_red();
void stop_blink_led_red();

#endif