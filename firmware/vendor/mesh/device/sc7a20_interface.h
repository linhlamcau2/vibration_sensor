#ifndef SC7A20_INTERFACE_H_
#define SC7A20_INTERFACE_H_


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

void i2c_sensor_init(void);
u8 i2c_sensor_read_byte(u8 reg_addr);
int start_up_config_sensor();
void vib_sensor_init();

bool is_sensor_drop(u32 magnitude);
bool is_sensor_shake(u32 magnitude);
u32 accel_magnitude_from_hex(uint8_t hx, uint8_t hy, uint8_t hz);
void sensor_get_vibration_stt(u8 *dat_arr, u8 len);

#endif /* SC7A20_INTERFACE_H_ */