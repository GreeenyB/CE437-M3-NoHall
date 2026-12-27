#ifndef HW_H
#define HW_H
#include <stdint.h>
#include <stdbool.h>
void hw_init(void);
uint32_t millis(void);
uint16_t wheel_count(void);
bool gps_pop(uint8_t *c);
uint32_t gps_faults(void);
void log_line(const char *line);
bool imu_begin(uint8_t *addr);  /* wakes one MPU6050 at 0x68/0x69 */
bool imu_z(uint8_t addr,int16_t *raw);
#endif
