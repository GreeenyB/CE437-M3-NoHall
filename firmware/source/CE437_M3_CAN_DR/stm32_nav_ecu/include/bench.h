#ifndef BENCH_H
#define BENCH_H
#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define GPS_FRESH_MS 2500u
#define GPS_LINE_CAP 96u
#define BENCH_CSV_HEADER "seq,t_ms,enc_count,imu_ok,gz_raw,gz_mdps,gps_valid,gps_age_ms,lat_e7,lon_e7,gps_used,gps_bad,gps_rx_err,imu_err,gps_bytes,gps_rmc"
typedef struct {
    uint32_t last_fix_ms, bad, bytes, rmc;
    int32_t lat_e7, lon_e7;
    char line[GPS_LINE_CAP];
    uint8_t n;
    bool collecting, ever, active;
} Gps;
void gps_feed(Gps *g, uint8_t byte, uint32_t now_ms);
bool gps_fresh(const Gps *g, uint32_t now_ms);
int32_t wheel_delta(uint16_t prev, uint16_t now, bool ab);
int32_t gyro_mdps(int16_t raw);
typedef struct {
    uint32_t seq, t_ms, gps_rx_err, imu_err;
    int32_t enc_count;
    int16_t gz_raw;
    bool imu_ok;
} Sample;
/* Returns length excluding NUL; zero if insufficient capacity. No dynamic allocation. */
size_t bench_csv(char *dst, size_t cap, const Sample *s, const Gps *g);
#endif
