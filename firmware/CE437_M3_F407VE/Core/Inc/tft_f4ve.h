#ifndef CE437_TFT_F4VE_H
#define CE437_TFT_F4VE_H
#include <stdbool.h>
#include <stdint.h>

// Profile F4VE V2.0 J1 + ILI9341 16-bit DBI; không bật cho board khác.
enum { TFT_WIDTH=320, TFT_HEIGHT=240, TFT_CHUNK_PIXELS=256 };
void tft_init(uint32_t now_ms);
// Poll khởi tạo hợp tác; true = đã gửi lệnh, không phải panel ACK.
bool tft_poll(uint32_t now_ms);
bool tft_ready(void);
// Đặt cửa sổ trong biên màn hình; từ chối nếu vượt biên, không cắt bớt.
bool tft_rect_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h);
// Ghi pixel; giới hạn bởi phần cửa sổ còn lại và TFT_CHUNK_PIXELS.
uint32_t tft_pixels(const uint16_t *rgb565,uint32_t count);
uint32_t tft_solid(uint16_t rgb565,uint32_t count);
#endif
