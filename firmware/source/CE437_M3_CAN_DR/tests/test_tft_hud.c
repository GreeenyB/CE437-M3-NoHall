#include "tft_hud.h"
#include "tft_f4ve.h"
#include <assert.h>
#include <stdint.h>
#include <string.h>
#include <stdio.h>
static unsigned begin_calls, remaining, writes;static bool ready;
bool tft_ready(void){return ready;}
bool tft_rect_begin(uint16_t x,uint16_t y,uint16_t w,uint16_t h){
 assert(w>0&&h>0&&x+w<=320u&&y+h<=240u&&w*h<=256u&&remaining==0u);
 ++begin_calls;remaining=w*h;return true;
}
uint32_t tft_pixels(const uint16_t *rgb,uint32_t n){assert(rgb&&n<=256u&&n==remaining);remaining=0;++writes;return n;}
uint32_t tft_solid(uint16_t c,uint32_t n){(void)c;assert(n<=256u&&n==remaining);remaining=0;++writes;return n;}
static void check_poll(uint32_t t){unsigned n=begin_calls;tft_hud_poll(t);assert(begin_calls-n<=1u&&remaining==0u);}
int main(void){
 tft_hud_rows_t r; tft_hud_format(NULL,r);
 assert(strstr(r[4],"--")&&strstr(r[8],"--"));
 tft_hud_snapshot_t s={.t_ms=10,.gps_age_ms=2500,.x_mm=INT32_MIN,.y_mm=INT32_MAX,.count=INT32_MIN,.speed_mm_s=INT16_MIN,.yaw_mrad=INT16_MIN,.mode=3,.can_ok=true,.wheel_valid=true,.position_valid=true,.heading_valid=true,.gps_fix=true,.gps_age_valid=true,.mode_valid=true};
 tft_hud_format(&s,r);
 assert(strstr(r[1],"RECOVERY")&&strstr(r[2],"FIX AGE 2.5S"));
 assert(strstr(r[4],"-2147483.648 M")&&strstr(r[5],"2147483.647 M"));
 assert(strstr(r[6],"-3276.8 CM/S")&&strstr(r[7],"-32768 MRAD")&&strstr(r[8],"-2147483648"));
 for(unsigned i=0;i<TFT_HUD_ROWS;i++)assert(strlen(r[i])==TFT_HUD_COLS);
 s.mode=255; s.gps_age_ms=UINT32_MAX; s.gps_fix=false;
 tft_hud_format(&s,r); assert(strstr(r[1],"--"));for(unsigned i=0;i<TFT_HUD_ROWS;i++)assert(strlen(r[i])==TFT_HUD_COLS);
 s.can_ok=s.wheel_valid=s.position_valid=s.heading_valid=s.gps_age_valid=false;
 tft_hud_format(&s,r);assert(strstr(r[3],"STALE")&&strstr(r[4],"--")&&strstr(r[6],"--")&&strstr(r[8],"--"));
 tft_hud_init(); check_poll(0); assert(writes==0);
 ready=true; tft_hud_update(&s);
 /* 20x15 tile phủ splash; thời gian giữ tính từ tile vẽ cuối. */
 for(unsigned i=0;i<300;i++)check_poll(UINT32_MAX-499u);
 assert(writes==300);
 for(unsigned i=0;i<600;i++)check_poll(499u); /* 999 ms vắt qua mốc tràn millis */
 assert(writes==300);
#if CE437_TFT_SELFTEST
 for(unsigned i=0;i<2000;i++)check_poll(5000+i);
 assert(writes==300);
#else
 check_poll(500u); /* mốc 1000 ms */
 for(unsigned i=0;i<1000;i++)check_poll(501+i);
 assert(writes==600);
 unsigned last=writes;
 for(unsigned i=0;i<1000;i++)check_poll(3000+i);
 assert(writes==last);
 s.mode_valid=true;s.mode=1;tft_hud_update(&s);
 for(unsigned i=0;i<300;i++)check_poll(5000+i);
 assert(writes>last&&writes<last+300);
#endif
 puts("TFT HUD host assertions PASS");
}
