#ifndef CE437_TFT_HUD_H
#define CE437_TFT_HUD_H

#include <stdbool.h>
#include <stdint.h>

/* Host-testable screen formatter and cooperative renderer; no framebuffer. */
#ifndef CE437_TFT_SELFTEST
#define CE437_TFT_SELFTEST 0
#endif

#define TFT_HUD_ROWS 10u
#define TFT_HUD_COLS 26u

/* An assumption about the speed ECU build, not measured wire/source detection. */
#ifndef TFT_HUD_INPUT_HALL
#define TFT_HUD_INPUT_HALL 0
#endif

typedef struct {
    uint32_t t_ms, gps_age_ms;
    int32_t x_mm, y_mm, count;
    int16_t speed_mm_s, yaw_mrad;
    uint8_t mode;
    bool can_ok, wheel_valid, position_valid, heading_valid;
    bool gps_fix, gps_age_valid, mode_valid;
} tft_hud_snapshot_t;

typedef char tft_hud_rows_t[TFT_HUD_ROWS][TFT_HUD_COLS + 1u];

/* Format fixed-width rows; NULL snapshot = unknown data. */
void tft_hud_format(const tft_hud_snapshot_t *s, tft_hud_rows_t rows);
/* Call once after startup. */
void tft_hud_init(void);
/* Call ~4 Hz from the 20 Hz loop. */
void tft_hud_update(const tft_hud_snapshot_t *s);
/* Idle call: one 16x16 tile (<=256 px) per call, never waits. */
void tft_hud_poll(uint32_t now_ms);

#endif
