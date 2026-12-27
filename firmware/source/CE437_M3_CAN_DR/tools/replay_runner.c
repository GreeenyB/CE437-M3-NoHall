/* HOST ONLY: stdin/stdout adapter to the *same M2 C core* as STM32 M3.
 * Private, generated integer input lines, no firmware hardware or NMEA parser.
 * Columns: seq,t_ms,enc_count,gz_mdps,lat_e7,lon_e7,gps_age_ms,mask.
 */
#include "dr2d.h"
#include <inttypes.h>
#include <stdio.h>

int main(void) {
    DrConfig cfg = dr_config_defaults();
    /* Known synthetic heading; intentionally introduce a +1% wheel scale error.
       Physical calibration must be measured independently. */
    cfg.meters_per_count = 0.02525;
    cfg.bias_dps = 0;
    cfg.heading0_deg = 0;
    cfg.calibration_confirmed = false;
    DrState st;
    if (!dr_init(&st, &cfg)) return 2;
    puts("t_ms,mode,x_m,y_m,yaw_rad,gps_used,recovery,pre_x_m,pre_y_m,pre_chain_ok,flags");
    char line[256];
    while (fgets(line, sizeof line, stdin)) {
        DrInput in = {0};
        uint32_t mask;
        char extra;
        if (sscanf(line, "%" SCNu32 ",%" SCNu32 ",%" SCNd32 ",%" SCNd32 ",%" SCNd32 ",%" SCNd32 ",%" SCNu32 ",%" SCNu32 " %c",
                   &in.seq, &in.t_ms, &in.enc_count, &in.gz_mdps, &in.lat_e7, &in.lon_e7,
                   &in.gps_age_ms, &mask, &extra) != 8 || mask > 1u)
            return 3;
        in.imu_ok = true; in.gps_valid = true; in.mask = mask != 0;
        DrOutput out;
        if (!dr_step(&st, &in, &out)) return 4;
        printf("%" PRIu32 ",%s,%.10f,%.10f,%.10f,%u,%u,",
               in.t_ms, dr_mode_name(out.mode), out.x_m, out.y_m, out.yaw_rad,
               (unsigned)out.gps_used, (unsigned)out.recovery);
        if (out.recovery) printf("%.10f,%.10f", out.pre_x_m, out.pre_y_m);
        else putchar(',');
        printf(",%u,%" PRIu32 "\n", (unsigned)out.pre_chain_ok, out.flags);
    }
    return ferror(stdin) || ferror(stdout) ? 5 : 0;
}
