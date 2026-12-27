#ifndef CE437_TFT_F4VE_H
#define CE437_TFT_F4VE_H
#include <stdbool.h>
#include <stdint.h>

// Explicit STM32_F4VE V2.0 J1 profile, ILI9341 16-bit DBI, landscape.
// Never enable on an unknown LCD/board/header. No reset or backlight GPIO control.
enum { TFT_WIDTH=320, TFT_HEIGHT=240, TFT_CHUNK_PIXELS=256 };
void tft_init(uint32_t now_ms);
// Cooperative write-only initialization. True means init commands have been
// transmitted, not that an LCD was detected or that it displayed pixels.
bool tft_poll(uint32_t now_ms);
bool tft_ready(void);
// Set a nonempty, fully in-bounds rectangle; reject rather than clip.
// Begin discards any unfinished previous window. All calls use one task only.
bool tft_rect_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h);
// Return actual number sent; bounded by both the current rectangle's remaining
// pixels and TFT_CHUNK_PIXELS. Call again in later loop passes if needed.
uint32_t tft_pixels(const uint16_t *rgb565,uint32_t count);
uint32_t tft_solid(uint16_t rgb565,uint32_t count);
#endif
