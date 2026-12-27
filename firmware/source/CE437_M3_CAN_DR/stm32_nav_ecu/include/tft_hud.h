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

/* Produces NUL-terminated, space-padded fixed-width ASCII rows.
   Accepts NULL to format unknown data. Does not touch display. */
void tft_hud_format(const tft_hud_snapshot_t *s, tft_hud_rows_t rows);
/* Call once after startup. Low-level controller init is separate. */
void tft_hud_init(void);
/* Call at ~4Hz from the 20Hz application after computing valid/fresh flags. */
void tft_hud_update(const tft_hud_snapshot_t *s);
/* Call opportunistically in idle loop, after estimator and CAN work.
   Performs at most one 16x16 tile write of <=256 pixels; never waits for millis. */
void tft_hud_poll(uint32_t now_ms);

#endif
