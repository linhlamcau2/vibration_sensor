#include "sensor.h"
#include "sc7a20_interface.h"

#define BUTTON_PIN	    	GPIO_PD4

int mode_wake_up_test = 0;
int mode_wake_up_test1 =0;
u8 count_check = 0;
u8 is_drop = 0;
u8 is_shake = 0;

void send_sensor_status(u8 stt)
{
	u8 data[8] ={0};
	data[0] = (u8) (0x0003 & 0xff);;
	data[1] = (u8) ((0x0003>>8) & 0xff); 
	data[2] = stt ;

	u16 gw_addr = 0x01;

	mesh_tx_cmd2normal_primary(SENSOR_STATUS, data, 8, gw_addr, 2);
}

int task_send_stt_sensor(void *param)
{
    if(is_drop)
    {
        LOGI("Sensor drop detected!");
        send_sensor_status(1);
        //To do: send drop event
    }
    else if(is_shake)
    {
        LOGI("Sensor shake detected!");
        send_sensor_status(2);
        //To do: send shake event
    }
    LOGI("Sensor status sent, going to sleep.");
    return 0; 
}

int task_req_sensor_to_sleep_mode(void *param)
{
    if(is_provision_success())                        // check button
    {
        if(is_pin_int_sensor_active() || is_button_active()) return 1;
        LOGI("Going to sleep mode with sensor and button wakeup");
        cpu_set_gpio_wakeup(INT_SENSOR_PIN, 0, 1);
        cpu_set_gpio_wakeup(BUTTON_PIN, 0, 1);
        cpu_sleep_wakeup(DEEPSLEEP_MODE_RET_SRAM_LOW32K, DEEPWAKEUP_SRC_PAD, clock_time() + 5000*CLOCK_SYS_CLOCK_1MS);
        return 0;
    }
    else{
        if(is_button_active()) return 1;
        LOGI("Going to sleep mode with button wakeup");
        cpu_set_gpio_wakeup(BUTTON_PIN, 0, 1);
        cpu_sleep_wakeup(DEEPSLEEP_MODE_RET_SRAM_LOW32K, DEEPWAKEUP_SRC_PAD, clock_time() + 5000*CLOCK_SYS_CLOCK_1MS);
    }
    return 1;
}

int task_check_sensor(void *param)
{
    u8 dat_arr[6] = {0};
    sensor_get_vibration_stt(dat_arr, 6);

    u32 magnitude = accel_magnitude_from_hex(dat_arr[1], dat_arr[3], dat_arr[5]);
    LOGI("%d", magnitude);
    if(is_sensor_drop(magnitude))
    {
        is_drop = 1;
        TASK_ADD(task_send_stt_sensor, NULL, 0, 0); // Example task registration
    }
    else if(is_sensor_shake(magnitude)) 
    {
        is_shake = 1;
    }
    if(!count_check)
    {
        //Todo: task end
        if(!is_drop)
        {
            TASK_ADD(task_send_stt_sensor, NULL, 0, 0); // Example task registration
        }
        TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 10, 100);
        return 0;
    }
    count_check--;
    return 1; 
}

int task_check_provision(void *param)
{
    if(is_provision_success())
    {
        LOGI("Device provisioned, going to sleep.");
        stop_blink_led_red();
        TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 0, 30000); // go to sleep after 10s
        return 0;
    }
    return 1;
}

int task_handle_button_keep(void *param)
{
    if(is_button_keep())
    {
        TASK_DEL(task_req_sensor_to_sleep_mode);
        LOGI("Button keep detected!");
        if(is_provision_success())
        {
            kick_out(0);
        }
        else{
            set_blink_led_red();
            TASK_ADD(task_check_provision, NULL, 50, 200); // check provision every 50ms
            // TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 0, 30000); // go to sleep after 30s
        }
        return 0;
    }
    return 1; 
}

void vib_sensor_init()
{
    i2c_sensor_init();
    
    if(mode_wake_up_test1 == 0)     //if device wake up from restart
    {
        start_up_config_sensor();
        TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 10, 0);
    }
    else // if device wake up from deep sleep
    {
        count_check = 10; // check 10 times
        TASK_ADD(task_check_sensor, NULL, 40, 0); // Example task registration
    }
}

int task_test(void *param)
{
    if(is_pin_int_sensor_active() || is_button_active())
    {
        LOGI("Sensor interrupt active detected!");
        return 1;
    }
    LOGD("Task test executed.");
    // cpu_set_gpio_wakeup(INT_SENSOR_PIN, 0, 1);
    cpu_set_gpio_wakeup(BUTTON_PIN, 0, 1);
    cpu_sleep_wakeup(DEEPSLEEP_MODE_RET_SRAM_LOW32K, DEEPWAKEUP_SRC_PAD, clock_time() + 5000*CLOCK_SYS_CLOCK_1MS);
    return 0; 
}

int task_start_up_sensor(void *param)
{
    LOGI("Start-up sensor configuration");
    start_up_config_sensor();
    return 0; 
}

extern u8 tbl_mac[6];
void sensor_init()
{
    TASK_INIT();
    init_gpio_in();
    init_gpio_out(1, 0); // Turn off both LEDs
    i2c_sensor_init();
    log_init();
    mode_wake_up_test = pm_is_MCU_deepRetentionWakeup();
	mode_wake_up_test1 = pm_get_wakeup_src();
    LOGI("Sensor module initialized: %d %d",mode_wake_up_test,mode_wake_up_test1);
    LOGI("MAC: %x %x %x %x %x %x",tbl_mac[0],tbl_mac[1],tbl_mac[2],tbl_mac[3],tbl_mac[4],tbl_mac[5]);
    
    TASK_ADD(task_handle_button_keep, NULL, 50, 0); // Example task registration
    i2c_sensor_init();

    // TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 10, 10000);
    if(mode_wake_up_test1 == 0)      //wake up from restart
    {
        TASK_ADD(task_start_up_sensor, NULL, 10, 500);
        TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 10, 4000);
    }
    else                            // wake up from deep sleep
    {
        if(!is_provision_success()) 
        {
            TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 10, 4000);
            return;
        }
        if(is_button_active())      // wake up from sensor interrupt
        {
            TASK_ADD(task_req_sensor_to_sleep_mode, NULL, 10, 4000);
        }
        else                         // wake up from button press
        {
            count_check = 10; // check 10 times
            TASK_ADD(task_check_sensor, NULL, 40, 0); 
        }
    }
}
