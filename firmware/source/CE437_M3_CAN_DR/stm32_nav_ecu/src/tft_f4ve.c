// Explicit board-only profile. No autodetection, reads, or external RESET/BL control.
// References: ST RM0090 FSMC/GPIO sections, ILI9341 controller datasheet (DBI
// 16-bit 8080-I, MADCTL, COLMOD, SWRESET, SLPOUT, DISPON), and the three-sheet
// STM32_F4VE_V2.0 board schematic (2016-01-05). This is not a JL-32 profile.
// Init command/settling sequence adapted from user-provided SmartT_V2_2_GrandFinal
// lcd.c LCD_Init and lcd_bus.c (confirmed by user on same kit); implemented
// as independent cooperative phases here, not blocking HAL_Delay calls.
#include "tft_f4ve.h"
#if !defined(CE437_TFT_PROFILE_F4VE_V2_J1) || CE437_TFT_PROFILE_F4VE_V2_J1 != 1
#error "TFT driver requires explicit CE437_TFT_PROFILE_F4VE_V2_J1=1"
#endif
#define REG32(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define REG16(a) (*(volatile uint16_t *)(uintptr_t)(a))
#define RCC_AHB1ENR REG32(0x40023830u)
#define RCC_AHB3ENR REG32(0x40023838u)
#define PORT_D 0x40020C00u
#define PORT_E 0x40021000u
#define FSMC_BCR1 REG32(0xA0000000u)
#define FSMC_BTR1 REG32(0xA0000004u)
#define LCD_CMD  REG16(0x60000000u)
#define LCD_DATA REG16(0x60080000u)   // FSMC A18, 16-bit width -> CPU address bit 19

typedef enum { OFF, POWER_WAIT, RESET_WAIT, SLEEP_WAIT, DISPLAY_WAIT, READY } Phase;
static Phase phase;
static uint32_t phase_start, remaining;

static void pin_af12(uint32_t base,unsigned pin) {
    uint32_t shift=pin*2u, pair=3u<<shift;
    uint32_t af_shift=(pin%8u)*4u, af_reg=base+0x20u+(pin/8u)*4u;
    // Configure AFR/type/speed/pulls before switching MODER.
    REG32(af_reg)=(REG32(af_reg)&~(15u<<af_shift))|(12u<<af_shift);
    REG32(base+0x04u)&=~(1u<<pin); // push-pull
    REG32(base+0x08u)=(REG32(base+0x08u)&~pair)|(2u<<shift); // fast (50MHz class)
    REG32(base+0x0Cu)&=~pair; // no internal pull
    REG32(base)=(REG32(base)&~pair)|(2u<<shift); // alternate function
}
static void init_bus(void) {
    // Only clock gates of GPIOD, GPIOE, FSMC; all unrelated clock bits preserved.
    RCC_AHB1ENR |= (1u<<3)|(1u<<4);
    (void)RCC_AHB1ENR;
    RCC_AHB3ENR |= 1u;
    (void)RCC_AHB3ENR;
    // Nonmultiplexed SRAM-style asynchronous memory access on NE1.
    // Disable Bank 1 region before pin/config changes. Reset-reserved bits
    // preserved; configure functional BCR bits explicitly.
    FSMC_BCR1 &= ~1u;
    FSMC_BCR1 = 0x00001090u; // reserved bit7=1 (RM0090), WREN=1, MWID=01 16-bit, SRAM
    // HCLK 16 MHz (62.5ns cycle): address setup 4 HCLK, DATAST 10 HCLK.
    // BTR1 mode A, extended timing off, same conservative read/write timing.
    // Bus turnaround 2 HCLK; no synchronous clock/burst features used.
    FSMC_BTR1 = 3u | (9u<<8) | (2u<<16);
    // Data bus mapping in STM32_F4VE_V2.0 J1 schematic:
    // D0 PD14,D1 PD15,D2 PD0,D3 PD1,D4..D12 PE7..PE15,D13 PD8,D14 PD9,D15 PD10.
    static const uint8_t pd_data[]={14,15,0,1,8,9,10};
    for(unsigned i=0;i<sizeof pd_data;++i) pin_af12(PORT_D,pd_data[i]);
    for(unsigned p=7;p<=15;++p) pin_af12(PORT_E,p);
    // D/C on A18 PD13, RD/WR PD4/PD5, CS on NE1 PD7 enabled last.
    pin_af12(PORT_D,13);pin_af12(PORT_D,4);pin_af12(PORT_D,5);pin_af12(PORT_D,7);
    FSMC_BCR1 |= 1u;
    (void)FSMC_BCR1;
    // PB1 (BL), NRST, touch interface are deliberately not configured.
}
/* Patch verified by the owner on this exact kit, 27/12/2026.
   Keep command and data assignments explicit halfword accesses. In this
   tested panel profile, send each 16-bit address-window parameter in a
   single LCD_DATA transaction, not two separate byte-parameter writes.
   This matches the local patch that made the SELF-TEST visible; the
   live HUD and all coordinate windows remain to be tested on hardware.
   Note: LCD_CMD/LCD_DATA were volatile uint16_t already before this patch;
   the explicit casts alone do not prove a previous 8-bit bus transaction. */
static void cmd(uint8_t v){LCD_CMD=(uint16_t)v;}
static void dat(uint8_t v){LCD_DATA=(uint16_t)v;}
static void reg1(uint8_t c,uint8_t v){cmd(c);dat(v);}
static void pair16(uint16_t v){LCD_DATA=v;}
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
            // Start from controller reset defaults; avoid undocumented panel-specific analog settings.
            cmd(0x28);               // display off while configuring
            reg1(0x3A,0x55);         // RGB565 DBI/DPI: one 16-bit memory transfer per pixel
            reg1(0x36,0x28);         // MV=1 swaps axes for landscape; BGR=1 (verify shield colors)
            cmd(0x11);               // sleep out, allow 150ms as in user-confirmed driver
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
    return phase==READY; // no physical-panel ACK/ID test
}
bool tft_ready(void){return phase==READY;}
bool tft_rect_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h) {
    if(!tft_ready()||!w||!h||x>=TFT_WIDTH||y>=TFT_HEIGHT||
       (uint32_t)x+w>TFT_WIDTH||(uint32_t)y+h>TFT_HEIGHT) return false;
    cmd(0x2A);pair16(x);pair16((uint16_t)(x+w-1u));
    cmd(0x2B);pair16(y);pair16((uint16_t)(y+h-1u));
    cmd(0x2C);
    remaining=(uint32_t)w*h;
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
    for(uint32_t i=0;i<n;++i)LCD_DATA=rgb565[i];
    remaining-=n;
    return n;
}
uint32_t tft_solid(uint16_t rgb565,uint32_t count) {
    uint32_t n=bounded(count);
    for(uint32_t i=0;i<n;++i)LCD_DATA=rgb565;
    remaining-=n;
    return n;
}
