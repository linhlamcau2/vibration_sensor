#include "sc7a20_interface.h"
#define SLAVE_DEVICE_ADDR  0x33
#define I2C_CLK_SPEED      400000  
#define THRESHOLD_DROP     700
#define THRESHOLD_SHAKE    1100

void i2c_sensor_init(void)
{
    i2c_gpio_set(I2C_GPIO_GROUP_C2C3);
    i2c_master_init(SLAVE_DEVICE_ADDR, (unsigned char)(CLOCK_SYS_CLOCK_HZ / (4 * I2C_CLK_SPEED)));
}

u8 i2c_sensor_read_byte(u8 reg_addr)
{
    u8 data =0;
    data = i2c_read_byte(reg_addr, 1);
    LOGI("i2c read: reg=0x%02x, val=0x%02x", reg_addr, data);
    return data;
}

int sensor_configure(u8 reg_addr, u8 value)
{
    u8 data = 0;
    i2c_write_byte(reg_addr, 1, value);
    sleep_us(100);
    data = i2c_read_byte(reg_addr, 1);
    if(data != value)
    {
        LOGE("Sensor config failed: reg=0x%02x, wrote=0x%02x, read=0x%02x", reg_addr, value, data);
        return -1;
    }
    return 0;
}

u32 isqrt(u32 n)
{
    u32 res = 0;
    u32 bit = 1UL << 30;

    while (bit > n)
        bit >>= 2;

    while (bit != 0)
    {
        if (n >= res + bit)
        {
            n -= res + bit;
            res = (res >> 1) + bit;
        }
        else
        {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

u32 accel_magnitude_from_hex(uint8_t hx, uint8_t hy, uint8_t hz)
{
    int8_t ax = (int8_t)hx;
    int8_t ay = (int8_t)hy;
    int8_t az = (int8_t)hz;

    int32_t sum =
        (int32_t)ax * ax +
        (int32_t)ay * ay +
        (int32_t)az * az;

    u32 mag = isqrt(sum);

    /* scale: 16 mg/LSB */
    return mag * 16;   // đơn vị mg
}

void sensor_get_vibration_stt(u8 *dat_arr, u8 len)
{
    if(len < 6)
    {
        LOGE("Buffer too small for sensor data");
        return -1;
    }
    u8 data = 0;
    while((data & 0x0f) != 0x0f)
    {
        data = i2c_read_byte(0x27, 1);
        sleep_us(30);
        wd_clear();
    }

    i2c_read_series(0x28, 1, dat_arr, 6);
    // LOGI("data xyz:");
    // LOGD_HEX(dat_arr, 6);
}

bool is_sensor_drop(u32 magnitude)
{
    if(magnitude < THRESHOLD_DROP)
    {
        return TRUE;
    }
    return FALSE;
}

bool is_sensor_shake(u32 magnitude)
{
    if(magnitude > THRESHOLD_SHAKE)
    {
        return TRUE;
    }
    return FALSE;
}


int start_up_config_sensor()
{
    u8 data = 0;
    data = i2c_read_byte(0x0F, 1);

    if(data != 0x11)
    {
        LOGE("SC7A20 not found! read 0x0F=0x%02x", data);
        return -1;
    }

    data = i2c_read_byte(0x70, 1);
    LOGI("SC7A20 0x70=0x%02x", data);

    if(sensor_configure(0x20, 0x00) != 0) // power down 
    {
        return -1;
    }

    i2c_write_byte(0x23,1,0x88);  // setup mode measurement

    sleep_us(130);
    i2c_write_byte(0x24,1,0x80);  // reboot memory
    i2c_write_byte(0x68,1,0xa5);  //

    sleep_us(220);

    if(i2c_read_byte(0x23, 1) != 0x00) // check normal mode
    {
        LOGE("SC7A20 not in normal mode!");
        return -1;
    }

    i2c_write_byte(0x58,1,0x02);
    i2c_write_byte(0x1f,1,0x00);    // reset setting sensor
    i2c_write_byte(0x20,1,0x3f);    // setting mode active 
    i2c_write_byte(0x21,1,0x81);    // high pass filter 
    i2c_write_byte(0x23,1,0x80);    // set up mode measurement
    i2c_write_byte(0x22,1,0x40);    // set up int event
    i2c_write_byte(0x25,1,0x02);    // active low event int

    i2c_write_byte(0x30,1,0x2a);    // motion detect
    i2c_write_byte(0x32,1,0x03);    // threshold
    i2c_write_byte(0x33,1,0x01);    // time active event 
    i2c_write_byte(0x1f,1,0x08);    // set ADC

    i2c_read_byte(0x22, 1);
    i2c_read_byte(0x23, 1);
    i2c_read_byte(0x25, 1);
    i2c_read_byte(0x30, 1);
    i2c_read_byte(0x32, 1);
    i2c_read_byte(0x33, 1);
    i2c_read_byte(0x1f, 1);

    i2c_write_byte(0x57,1,0x00);

    sleep_us(120);
    if(sensor_configure(0x32, 0x05) != 0)
    {
        return -1;
    }

    u8 dat_arr[6] = {0};
    sensor_get_vibration_stt(dat_arr, 6);

    LOGI("SC7A20 configured successfully");
    return 0;
}

