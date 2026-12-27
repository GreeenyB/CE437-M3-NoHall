#ifndef CE437_TFT_F4VE_H
#define CE437_TFT_F4VE_H
#include <stdbool.h>
#include <stdint.h>

// F4VE V2.0 J1 + ILI9341 16-bit DBI profile; do not enable on other boards.
enum { TFT_WIDTH=320, TFT_HEIGHT=240, TFT_CHUNK_PIXELS=256 };
void tft_init(uint32_t now_ms);
// Cooperative init poll; true = commands sent, not panel ACK.
bool tft_poll(uint32_t now_ms);
bool tft_ready(void);
// Set an in-bounds rectangle; rejects instead of clipping.
bool tft_rect_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h);
// Write pixels; bounded by remaining rect and TFT_CHUNK_PIXELS.
uint32_t tft_pixels(const uint16_t *rgb565,uint32_t count);
uint32_t tft_solid(uint16_t rgb565,uint32_t count);
#endif
