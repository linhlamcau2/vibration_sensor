#include "sensor.h"

enum
{
    BUTTON_NONE =0,
    BUTTON_PRESS,
    BUTTON_KEEP,
};

u8 button_stt = BUTTON_NONE;
u32 tick_start_press = 0;

u8 is_button_active()
{
    return (gpio_read(BUTTON_PIN) == 0);
}
u8 is_button_pressed()
{
    return (button_stt == BUTTON_PRESS);
}
u8 is_button_keep()
{
    return (button_stt == BUTTON_KEEP);
}

u8 is_pin_int_sensor_active()
{
    return (gpio_read(INT_SENSOR_PIN) == 0);
}

void set_led_green(u8 on)
{
    gpio_write(LED_GREEN_PIN, on ? 0 : 1);
}

void set_led_red(u8 on)
{
    gpio_write(LED_RED_PIN, on ? 0 : 1);
}

int task_read_button(void *param)
{
    if(is_button_active())
    {
        if(button_stt == BUTTON_NONE)
        {
            button_stt = BUTTON_PRESS;
            tick_start_press = clock_time_ms();
        }
        else if(button_stt == BUTTON_PRESS)
        {
            if(is_due_time(clock_time_ms(),tick_start_press + 2000)) // keep 2s
            {
                button_stt = BUTTON_KEEP;
            }
        }
    }
    else
    {
        button_stt = BUTTON_NONE;
    }

    return 1;
}

int task_blink_led_red(void *param)
{
    static u8 led_stt = 0;
    led_stt = !led_stt;
    set_led_red(led_stt);
    return 1; 
}

void set_blink_led_red()
{
    TASK_ADD(task_blink_led_red, NULL, 300, 0); 
}

void stop_blink_led_red()
{
    TASK_DEL(task_blink_led_red);
    set_led_red(0); // turn off red LED
}

void init_gpio_in()
{
    // Initialize button pin
    gpio_set_func(BUTTON_PIN, AS_GPIO);
    gpio_set_output_en(BUTTON_PIN, 0);
    gpio_set_input_en(BUTTON_PIN, 1);
    gpio_setup_up_down_resistor(BUTTON_PIN, PM_PIN_PULLUP_10K);

    // Initialize sensor interrupt pin
    gpio_set_func(INT_SENSOR_PIN, AS_GPIO);
    gpio_set_output_en(INT_SENSOR_PIN, 0);
    gpio_set_input_en(INT_SENSOR_PIN, 1);
    gpio_setup_up_down_resistor(INT_SENSOR_PIN, PM_PIN_PULLUP_10K);

    TASK_ADD(task_read_button, NULL, 50, 200); 
}

void init_gpio_out(u8 led_red_stt, u8 led_green_stt)
{
    gpio_set_func(LED_RED_PIN, AS_GPIO);
    gpio_set_output_en(LED_RED_PIN, 1);
    gpio_set_input_en(LED_RED_PIN, 0);
    gpio_write(LED_RED_PIN, led_red_stt ? 0 : 1); 

    gpio_set_func(LED_GREEN_PIN, AS_GPIO);
    gpio_set_output_en(LED_GREEN_PIN, 1);
    gpio_set_input_en(LED_GREEN_PIN, 0);
    gpio_write(LED_GREEN_PIN, led_green_stt ? 0 : 1); 
}
