#ifndef DR2D_H
#define DR2D_H
#include <stdbool.h>
#include <stdint.h>

#define DR_PI 3.14159265358979323846
#define DR_GPS_AGE_UNKNOWN UINT32_MAX

typedef enum { DR_WAIT_FIX, DR_GPS_TRACK, DR_OUTAGE, DR_RECOVERY } DrMode; /* chưa fix -> bám GPS -> mất GPS -> có fix lại */
typedef enum { DR_NO_POSITION, DR_GPS_ANCHOR, DR_HEURISTIC, DR_DEGRADED } DrQuality;
enum {
    DR_F_NO_FIX       = 1u << 0,
    DR_F_MASKED       = 1u << 1,
    DR_F_GPS_STALE    = 1u << 2,
    DR_F_GPS_REJECT   = 1u << 3,
    DR_F_TIME_GAP     = 1u << 4,
    DR_F_IMU_BAD      = 1u << 5,
    DR_F_WHEEL_BAD    = 1u << 6,
    DR_F_HEADING_LOST = 1u << 7,
    DR_F_PATH_LOST    = 1u << 8,
    DR_F_UNCALIBRATED = 1u << 9,
    DR_F_FWD_ONLY     = 1u << 10,
    DR_F_WAIT_NEW_GPS = 1u << 11
};

typedef struct {
    double meters_per_count, bias_dps, heading0_deg;
    int gyro_sign, wheel_sign;           /* +1/-1; bias tính theo toạ độ cảm biến thô */
    bool quadrature, calibration_confirmed;
    double max_speed_mps;               /* từ chối thay vì âm thầm chặn giá trị */
    uint32_t max_dt_ms, fresh_ms, apply_age_ms;
    double gps_nominal_m, wheel_frac, yaw0_unc_deg, bias_unc_dps;
} DrConfig;

typedef struct {
    uint32_t seq, t_ms;
    int32_t enc_count;                   /* count tích luỹ có dấu int32 kiểu M1, bão hoà */
    bool imu_ok;
    int32_t gz_mdps;                     /* mdps kiểu M1 (mili-độ/giây), trước khi trừ bias */
    bool gps_valid, mask;                /* mask không làm đổi tính hợp lệ gốc của fix */
    uint32_t gps_age_ms;                 /* tuổi từ lúc receiver nhận xong; giá trị đặc biệt = không rõ */
    int32_t lat_e7, lon_e7;              /* chỉ đúng khi gps_valid */
} DrInput;

typedef struct {
    DrMode mode;
    DrQuality quality;
    uint32_t flags;
    bool gps_fresh, gps_new, gps_used, positioned, heading_ok, chain_ok;
    bool uncertainty_known, recovery;
    double x_m, y_m, yaw_rad, uncertainty_m, yaw_unc_deg;
    double gps_x_m, gps_y_m;             /* chỉ đúng khi gps_xy_known */
    bool gps_xy_known;
    double pre_x_m, pre_y_m, recovery_innovation_m;  /* chỉ dùng khi recovery */
    bool pre_chain_ok, pre_uncertainty_known;
    double pre_uncertainty_m;
    uint32_t outage_ms, since_anchor_ms; /* chỉ có ở sự kiện recovery, chốt tại thời điểm chuyển trạng thái */
    double ds_m, dt_s;                  /* ds chỉ đúng khi wheel_delta_ok */
    bool wheel_delta_ok, propagated;
} DrOutput;

/* State cục bộ trong instance, không cấp phát động; một task gọi dr_step. */
typedef struct {
    DrConfig cfg;
    DrMode mode;
    bool have_input, positioned, heading_ok, chain_ok, have_seen_fix;
    bool wait_new, have_used_fix;
    uint32_t last_seen_fix, last_used_fix, outage_start, anchor_tick;
    DrInput prev;
    double lat0_deg, lon0_deg, cos_lat0;
    double x, y, yaw, uncertainty, yaw_unc_deg;
} DrState;

/* Chỉ là mặc định cho các tham số thuật toán; hệ số xung, heading, bias phải truyền rõ. */
DrConfig dr_config_defaults(void);
bool dr_init(DrState *s, const DrConfig *cfg);
/* false: input lỗi/trùng/lùi, state giữ nguyên. */
bool dr_step(DrState *s, const DrInput *in, DrOutput *out);
const char *dr_mode_name(DrMode m);
const char *dr_quality_name(DrQuality q);
#endif
