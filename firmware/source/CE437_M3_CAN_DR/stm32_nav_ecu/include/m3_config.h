#ifndef M3_CONFIG_H
#define M3_CONFIG_H
/* Update BOTH target images after independent calibration. Keep false until measured.
   25 mm is a virtual distance for hand/PWM demo, NOT a measurement of a wheel. */
#ifndef M3_MM_PER_COUNT
#define M3_MM_PER_COUNT 25.0
#endif
#ifndef M3_GYRO_BIAS_DPS
#define M3_GYRO_BIAS_DPS 0.0
#endif
#ifndef M3_HEADING0_DEG
#define M3_HEADING0_DEG 0.0 /* +X east, +Y north, yaw ccw; reference heading required */
#endif
#ifndef M3_CALIBRATED
#define M3_CALIBRATED 0
#endif
#ifndef M3_LOCAL_ORIGIN
#define M3_LOCAL_ORIGIN 0
#endif
#ifndef M3_GPS_MASK_MS
#define M3_GPS_MASK_MS 0u /* compile-time mask duration from first fix + mask delay */
#endif
#ifndef M3_GPS_MASK_DELAY_MS
#define M3_GPS_MASK_DELAY_MS 5000u
#endif
/* Build script defaults to this confirmed owner kit profile. Raw/custom builds
   without the profile define remain safe-off. For other kits, use --no-tft. */
#ifndef CE437_TFT_PROFILE_F4VE_V2_J1
#define CE437_TFT_PROFILE_F4VE_V2_J1 0
#endif
#ifndef CE437_TFT_SELFTEST
#define CE437_TFT_SELFTEST 0
#endif
#if (CE437_TFT_PROFILE_F4VE_V2_J1 != 0 && CE437_TFT_PROFILE_F4VE_V2_J1 != 1) || (CE437_TFT_SELFTEST != 0 && CE437_TFT_SELFTEST != 1)
#error "TFT profile and selftest must be 0 or 1"
#endif
#if CE437_TFT_SELFTEST && !CE437_TFT_PROFILE_F4VE_V2_J1
#error "Selftest requires explicit F4VE V2 J1 TFT profile"
#endif
#endif
