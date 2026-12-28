// STM32_F4VE V2.0 J1 + ILI9341 (DBI 16-bit, nằm ngang) trên FSMC NE1.
// Chân/timing theo RM0090 của ST, datasheet ILI9341 và sơ đồ F4VE V2.0;
// Chuỗi init tham khảo từ SmartT_V2_2_GrandFinal (lcd.c/lcd_bus.c).
#include "tft_f4ve.h"
#if !defined(CE437_TFT_PROFILE_F4VE_V2_J1) || CE437_TFT_PROFILE_F4VE_V2_J1 != 1
#error "TFT driver requires explicit CE437_TFT_PROFILE_F4VE_V2_J1=1"
#endif
/* Điểm chèn test: test trace trên host chuyển macro MMIO sang bus giả. */
#if defined(CE437_TFT_TRACE_TEST) && CE437_TFT_TRACE_TEST
extern volatile uint32_t *tft_test_reg32(uintptr_t address);
extern void tft_test_write16(uintptr_t address, uint16_t value);
#define REG32(a) (*tft_test_reg32((uintptr_t)(a)))
#define WRITE16(a,v) tft_test_write16((uintptr_t)(a),(uint16_t)(v))
#else
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define WRITE16(a,v) (*(volatile uint16_t *)(uintptr_t)(a)=(uint16_t)(v))
#endif
#define RCC_AHB1ENR REG32(0x40023830u)
#define RCC_AHB3ENR REG32(0x40023838u)
#define PORT_D 0x40020C00u
#define PORT_E 0x40021000u
#define FSMC_BCR1 REG32(0xA0000000u)
#define FSMC_BTR1 REG32(0xA0000004u)
#define LCD_CMD  0x60000000u
#define LCD_DATA 0x60080000u   // FSMC dùng A18, bus 16-bit -> bit địa chỉ 19 của CPU

typedef enum { OFF, POWER_WAIT, RESET_WAIT, SLEEP_WAIT, DISPLAY_WAIT, READY } Phase;
static Phase phase;
static uint32_t phase_start, remaining;

static void pin_af12(uint32_t base,unsigned pin) {
    uint32_t shift=pin*2u, pair=3u<<shift;
    uint32_t af_shift=(pin%8u)*4u, af_reg=base+0x20u+(pin/8u)*4u;
    // Cấu hình AFR/kiểu/tốc độ/pull trước khi chuyển MODER.
    REG32(af_reg)=(REG32(af_reg)&~(15u<<af_shift))|(12u<<af_shift);
    REG32(base+0x04u)&=~(1u<<pin); // push-pull
    REG32(base+0x08u)=(REG32(base+0x08u)&~pair)|(3u<<shift); // tốc độ rất cao
    REG32(base+0x0Cu)&=~pair; // không pull nội
    REG32(base)=(REG32(base)&~pair)|(2u<<shift); // chức năng thay thế (AF)
}
static void init_bus(void) {
    // Chỉ bật clock GPIOD, GPIOE, FSMC; giữ nguyên các bit clock khác.
    RCC_AHB1ENR |= (1u<<3)|(1u<<4);
    (void)RCC_AHB1ENR;
    RCC_AHB3ENR |= 1u;
    (void)RCC_AHB3ENR;
    // Async SRAM trên NE1: tắt bank, cấu hình chân, rồi đặt BCR/BTR.
    FSMC_BCR1 &= ~1u;
    // Chân dữ liệu: D0 PD14, D1 PD15, D2 PD0, D3 PD1, D4-D12 PE7-PE15, D13 PD8, D14 PD9, D15 PD10.
    static const uint8_t pd_data[]={14,15,0,1,8,9,10};
    for(unsigned i=0;i<sizeof pd_data;++i) pin_af12(PORT_D,pd_data[i]);
    for(unsigned p=7;p<=15;++p) pin_af12(PORT_E,p);
    // D/C ở A18 (PD13), RD/WR PD4/PD5, CS ở NE1 (PD7) bật sau cùng.
    pin_af12(PORT_D,13);pin_af12(PORT_D,4);pin_af12(PORT_D,5);pin_af12(PORT_D,7);
    // async SRAM, WREN, MWID 16-bit, không wait/burst/extended timing
    FSMC_BCR1 = 0x00001090u;
    // BTR 0x0FF009F5: ADDSET 5, ADDHLD 15, DATAST 9, BUSTURN 0 (HSI16).
    FSMC_BTR1 = 5u|(15u<<4)|(9u<<8)|(0u<<16)|(15u<<20)|(15u<<24);
    FSMC_BCR1 |= 1u;
    (void)FSMC_BCR1;
    // Cố ý không cấu hình PB1 (đèn nền), NRST, giao tiếp cảm ứng.
}
/* CASET/PASET cần 4 byte tham số mỗi trục (start_H, start_L, end_H, end_L),
   mỗi byte một lần ghi 16-bit; mỗi pixel RGB565 là một lần ghi 16-bit. */
static void cmd(uint8_t v){WRITE16(LCD_CMD,v);}
static void dat(uint8_t v){WRITE16(LCD_DATA,v);}
static void reg1(uint8_t c,uint8_t v){cmd(c);dat(v);}
static void address16(uint16_t v){dat((uint8_t)(v>>8));dat((uint8_t)v);}
static bool elapsed(uint32_t now,uint32_t ms){return (uint32_t)(now-phase_start)>=ms;}
void tft_init(uint32_t now_ms) {
    init_bus(); remaining=0; phase=POWER_WAIT; phase_start=now_ms;
}
bool tft_poll(uint32_t now_ms) {
    switch(phase) {
    case POWER_WAIT:
        if(elapsed(now_ms,100u)) {cmd(0x01);phase=RESET_WAIT;phase_start=now_ms;}
        break;
    case RESET_WAIT:
        if(elapsed(now_ms,150u)) {
            // giá trị mặc định của controller, không chỉnh analog riêng cho panel
            cmd(0x28);               // tắt hiển thị trong lúc cấu hình
            reg1(0x3A,0x55);         // RGB565, 16-bit/pixel
            reg1(0x36,0x28);         // xoay ngang (MV=1), thứ tự màu BGR
            cmd(0x11);               // thoát sleep, chờ 150 ms
            phase=SLEEP_WAIT;phase_start=now_ms;
        }
        break;
    case SLEEP_WAIT:
        if(elapsed(now_ms,150u)) {cmd(0x29);phase=DISPLAY_WAIT;phase_start=now_ms;}
        break;
    case DISPLAY_WAIT:
        if(elapsed(now_ms,50u)) phase=READY;
        break;
    case OFF:case READY:break;
    }
    return phase==READY; // không có test ACK/ID với panel thật
}
bool tft_ready(void){return phase==READY;}
bool tft_rect_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h) {
    if(!tft_ready()||!w||!h||x>=TFT_WIDTH||y>=TFT_HEIGHT||
       (uint32_t)x+w>TFT_WIDTH||(uint32_t)y+h>TFT_HEIGHT) return false;
    cmd(0x2A);address16(x);address16((uint16_t)(x+w-1u));
    cmd(0x2B);address16(y);address16((uint16_t)(y+h-1u));
    cmd(0x2C);
    remaining=(uint32_t)w*h; /* số pixel còn lại của cửa sổ */
    return true;
}
static uint32_t bounded(uint32_t n) {
    if(!tft_ready())return 0;
    if(n>remaining)n=remaining;
    if(n>TFT_CHUNK_PIXELS)n=TFT_CHUNK_PIXELS;
    return n;
}
uint32_t tft_pixels(const uint16_t* rgb565,uint32_t count) {
    if(!rgb565)return 0;
    uint32_t n=bounded(count);
    for(uint32_t i=0;i<n;++i)WRITE16(LCD_DATA,rgb565[i]);
    remaining-=n;
    return n;
}
uint32_t tft_solid(uint16_t rgb565,uint32_t count) {
    uint32_t n=bounded(count);
    for(uint32_t i=0;i<n;++i)WRITE16(LCD_DATA,rgb565);
    remaining-=n;
    return n;
}
