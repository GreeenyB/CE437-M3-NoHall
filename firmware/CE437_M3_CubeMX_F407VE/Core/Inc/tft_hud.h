#ifndef CE437_TFT_HUD_H
#define CE437_TFT_HUD_H

#include <stdbool.h>
#include <stdint.h>

/* Bộ định dạng màn hình chạy test được trên host + renderer hợp tác; không framebuffer. */
#ifndef CE437_TFT_SELFTEST
#define CE437_TFT_SELFTEST 0
#endif

#define TFT_HUD_ROWS 10u
#define TFT_HUD_COLS 26u

/* Giả định về bản build của ECU tốc độ, không phải đo dây/nguồn tín hiệu thực tế. */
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

/* Định dạng các dòng cố định 26 cột; snapshot NULL = dữ liệu chưa rõ. */
void tft_hud_format(const tft_hud_snapshot_t *s, tft_hud_rows_t rows);
/* Gọi một lần sau khi khởi động. */
void tft_hud_init(void);
/* Gọi ~4 Hz từ vòng lặp 20 Hz. */
void tft_hud_update(const tft_hud_snapshot_t *s);
/* Gọi lúc rảnh: mỗi lần vẽ đúng 1 tile 16x16 (<=256 px), không chờ. */
void tft_hud_poll(uint32_t now_ms);

#endif
