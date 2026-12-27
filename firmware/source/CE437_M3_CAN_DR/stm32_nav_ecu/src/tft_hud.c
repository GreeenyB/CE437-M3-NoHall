#include "tft_hud.h"
#include "tft_f4ve.h"
#include <stddef.h>
#include <string.h>

#define HUD_W 320u
#define HUD_H 240u
#define CELL_X 12u
#define CELL_Y 16u
#define STRIP 160u
#define ROW_X 4u
#define ROW_Y 8u
#define ROW_PITCH 22u

#define BG 0x0884u      /* dark navy */
#define FG 0xFFFFu
#define MUTED 0xBDF7u
#define CYAN 0x07FFu
#define GREEN 0x07E0u
#define AMBER 0xFDC0u
#define RED 0xF800u

_Static_assert(ROW_X+CELL_X*TFT_HUD_COLS<=HUD_W,"HUD columns outside display");
_Static_assert(ROW_Y+ROW_PITCH*(TFT_HUD_ROWS-1u)+CELL_Y<=HUD_H,"HUD rows outside display");

/* Original compact row-mask glyphs. Bit 4 is the left-most pixel. */
static const uint8_t digits[10][7] = {
    {14,17,19,21,25,17,14},{4,12,4,4,4,4,14},
    {14,17,1,2,4,8,31},{30,1,1,14,1,1,30},
    {2,6,10,18,31,2,2},{31,16,16,30,1,1,30},
    {14,16,16,30,17,17,14},{31,1,2,4,8,8,8},
    {14,17,17,14,17,17,14},{14,17,17,15,1,1,14}
};
static const uint8_t letters[26][7] = {
    {14,17,17,31,17,17,17},{30,17,17,30,17,17,30},
    {14,17,16,16,16,17,14},{30,17,17,17,17,17,30},
    {31,16,16,30,16,16,31},{31,16,16,30,16,16,16},
    {14,17,16,23,17,17,15},{17,17,17,31,17,17,17},
    {14,4,4,4,4,4,14},{1,1,1,1,17,17,14},
    {17,18,20,24,20,18,17},{16,16,16,16,16,16,31},
    {17,27,21,21,17,17,17},{17,25,21,19,17,17,17},
    {14,17,17,17,17,17,14},{30,17,17,30,16,16,16},
    {14,17,17,17,21,18,13},{30,17,17,30,20,18,17},
    {15,16,16,14,1,1,30},{31,4,4,4,4,4,4},
    {17,17,17,17,17,17,14},{17,17,17,17,17,10,4},
    {17,17,17,21,21,21,10},{17,17,10,4,10,17,17},
    {17,17,10,4,4,4,4},{31,1,2,4,8,16,31}
};
static uint8_t glyph(char c, unsigned row)
{
    if(row>=7u) return 0;
    if(c>='0'&&c<='9') return digits[(unsigned)(c-'0')][row];
    if(c>='A'&&c<='Z') return letters[(unsigned)(c-'A')][row];
    switch(c) {
    case ' ': return 0;
    case '-': return row==3u ? 14u : 0u;
    case '_': return row==6u ? 31u : 0u;
    case '.': return row>=5u ? 4u : 0u;
    case '/': return (uint8_t)(1u << ((row*4u)/6u));
    case ':': return (row==2u||row==4u) ? 4u : 0u;
    case '(': return (row==0u||row==6u)?2u:4u;
    case ')': return (row==0u||row==6u)?8u:4u;
    default: { static const uint8_t unknown[7]={14,17,1,2,4,0,4}; return unknown[row]; }
    }
}

typedef struct { char *p; unsigned len; } row_writer_t;
static void append_char(row_writer_t *w, char c)
{
    if(w->len<TFT_HUD_COLS) w->p[w->len++]=c;
}
static void append_text(row_writer_t *w,const char *s)
{
    while(*s&&w->len<TFT_HUD_COLS) append_char(w,*s++);
}
static void append_uint(row_writer_t *w,uint32_t n)
{
    char tmp[10];
    unsigned k=0;
    do {tmp[k++]=(char)('0'+n%10u); n/=10u;} while(n!=0u);
    while(k) append_char(w,tmp[--k]);
}
static uint32_t magnitude(int32_t n)
{
    /* Avoid undefined abs(INT32_MIN). */
    return n<0 ? 0u-(uint32_t)n : (uint32_t)n;
}
static void append_int(row_writer_t *w,int32_t n)
{
    if(n<0) append_char(w,'-');
    append_uint(w,magnitude(n));
}
static void append_fixed(row_writer_t *w,int32_t n,uint32_t unit,unsigned decimals)
{
    uint32_t v=magnitude(n);
    if(n<0) append_char(w,'-');
    append_uint(w,v/unit);
    if(decimals) {
        append_char(w,'.');
        uint32_t rest=v%unit;
        for(unsigned i=0;i<decimals;i++) {
            unit/=10u;
            append_char(w,(char)('0'+rest/unit));
            rest%=unit;
        }
    }
}
static row_writer_t begin_row(tft_hud_rows_t rows,unsigned row,const char *prefix)
{
    memset(rows[row],' ',TFT_HUD_COLS);
    rows[row][TFT_HUD_COLS]='\0';
    row_writer_t w={rows[row],0};
    append_text(&w,prefix);
    return w;
}
static const char *mode_name(unsigned m)
{
    switch(m) {case 0:return "WAIT_FIX";case 1:return "GPS_TRACK";case 2:return "OUTAGE";case 3:return "RECOVERY";default:return "--";}
}

void tft_hud_format(const tft_hud_snapshot_t *s,tft_hud_rows_t rows)
{
    row_writer_t w;
    (void)begin_row(rows,0,"CE437 M3 / NAV ECU");
    w=begin_row(rows,1,"MODE  ");
    append_text(&w,s&&s->mode_valid?mode_name(s->mode):"--");
    w=begin_row(rows,2,"GPS   ");
    if(!s||(!s->gps_age_valid&&!s->gps_fix)) append_text(&w,"--");
    else append_text(&w,s->gps_fix?"FIX":"NO FIX");
    append_text(&w," AGE ");
    if(s&&s->gps_age_valid) {
        append_uint(&w,s->gps_age_ms/1000u);
        append_char(&w,'.');
        append_char(&w,(char)('0'+s->gps_age_ms%1000u/100u));
        append_char(&w,'S');
    } else append_text(&w,"--");
    w=begin_row(rows,3,"CAN   ");
    append_text(&w,s?(s->can_ok?"OK":"STALE"):"--");
    append_text(&w," WHEEL ");
    append_text(&w,s&&s->can_ok?(s->wheel_valid?"OK":"--"):"--");
    w=begin_row(rows,4,"X     ");
    if(s&&s->position_valid) {append_fixed(&w,s->x_mm,1000u,3u);append_text(&w," M");}
    else append_text(&w,"--");
    w=begin_row(rows,5,"Y     ");
    if(s&&s->position_valid) {append_fixed(&w,s->y_mm,1000u,3u);append_text(&w," M");}
    else append_text(&w,"--");
    w=begin_row(rows,6,"SPEED ");
    if(s&&s->can_ok&&s->wheel_valid) {append_fixed(&w,s->speed_mm_s,10u,1u);append_text(&w," CM/S");}
    else append_text(&w,"--");
    w=begin_row(rows,7,"YAW   ");
    if(s&&s->heading_valid) {append_int(&w,s->yaw_mrad);append_text(&w," MRAD");}
    else append_text(&w,"--");
    w=begin_row(rows,8,"COUNT ");
    if(s&&s->can_ok&&s->wheel_valid) append_int(&w,s->count);
    else append_text(&w,"--");
#if TFT_HUD_INPUT_HALL
    (void)begin_row(rows,9,"SRC HALL (ASSUMED)");
#else
    (void)begin_row(rows,9,"SRC PWM SIM (ASSUMED)");
#endif
}

/* Each transfer is one 16x16 tile. Full scene paints once on a transition.
   A pending snapshot is latched between dirty batches; rapid count changes
   cannot restart a partially painted batch. No target framebuffer. */
#define TILE 16u
#define TX (HUD_W/TILE)
#define TY (HUD_H/TILE)
#define NT (TX*TY)
#define RGB(r,g,b) ((uint16_t)((((r)&248u)<<8)|(((g)&252u)<<3)|((b)>>3)))
#define NAVY RGB(8,18,32)
#define PANEL RGB(15,31,49)
#define BAND RGB(19,39,59)
#define LINE RGB(42,66,89)
#define INK RGB(235,245,255)
#define SUB RGB(139,167,188)
#define TEAL RGB(61,222,215)
#define GOLD RGB(255,190,80)
#define GOOD RGB(88,216,147)
#define BAD RGB(255,102,111)
#define TEAL_DARK RGB(15,64,69)
#define AMBER_DARK RGB(69,47,22)
#define GREEN_DARK RGB(20,61,51)
#define RED_DARK RGB(71,30,44)
_Static_assert(HUD_W%TILE==0 && HUD_H%TILE==0 && TILE*TILE<=TFT_CHUNK_PIXELS,"tile must fit bus");
typedef enum {SPLASH, SPLASH_HOLD, LIVE} phase_t;
static phase_t phase;
static uint32_t splash_done_ms;
static uint8_t dirty[(NT+7u)/8u];
static unsigned dirty_count,cursor;
static unsigned tile_x,tile_y;
static uint16_t pixel[TILE*TILE];
static tft_hud_rows_t current,latest;
static bool pending;

static void mark_tile(unsigned i){
    uint8_t bit=(uint8_t)(1u<<(i%8u));
    if(!(dirty[i/8u]&bit)){dirty[i/8u]|=bit;++dirty_count;}
}
static void mark_rect(unsigned x,unsigned y,unsigned w,unsigned h){
    for(unsigned r=y/TILE;r<=(y+h-1u)/TILE;r++)
        for(unsigned c=x/TILE;c<=(x+w-1u)/TILE;c++)mark_tile(r*TX+c);
}
static void mark_all(void){
    memset(dirty,0,sizeof dirty);dirty_count=0;cursor=0;
    for(unsigned i=0;i<NT;i++)mark_tile(i);
}
static bool intersects(unsigned x,unsigned y,unsigned w,unsigned h){
    return x<tile_x+TILE && y<tile_y+TILE && x+w>tile_x && y+h>tile_y;
}
static void rect(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t color){
    if(!w||!h||!intersects(x,y,w,h))return;
    unsigned ax=x>tile_x?x:tile_x, ay=y>tile_y?y:tile_y;
    unsigned bx=x+w<tile_x+TILE?x+w:tile_x+TILE;
    unsigned by=y+h<tile_y+TILE?y+h:tile_y+TILE;
    for(unsigned yy=ay;yy<by;yy++)for(unsigned xx=ax;xx<bx;xx++)
        pixel[(yy-tile_y)*TILE+xx-tile_x]=color;
}
static void panel(unsigned x,unsigned y,unsigned w,unsigned h,uint16_t fill){
    rect(x,y,w,h,LINE);rect(x+1,y+1,w-2,h-2,fill);
}
static void text(unsigned x,unsigned y,const char*s,unsigned scale,uint16_t color){
    unsigned n=(unsigned)strlen(s), cw=6u*scale;
    if(!n||!intersects(x,y,n*cw,7u*scale))return;
    for(unsigned j=0;j<n;j++){
        unsigned cx=x+j*cw;
        if(!intersects(cx,y,5u*scale,7u*scale))continue;
        for(unsigned yy=0;yy<7;yy++){
            if(y+yy*scale>=tile_y+TILE||y+(yy+1u)*scale<=tile_y)continue;
            uint8_t bits=glyph(s[j],yy);
            for(unsigned xx=0;xx<5;xx++)if(bits&(1u<<(4u-xx)))
                rect(cx+xx*scale,y+yy*scale,scale,scale,color);
        }
    }
}
static void centered(unsigned x,unsigned y,unsigned w,const char*s,unsigned scale,uint16_t color){
    unsigned n=(unsigned)strlen(s);
    if(n*scale*6u<=w)text(x+(w-n*scale*6u)/2u,y,s,scale,color);
}
static unsigned slice(char out[TFT_HUD_COLS+1],const char *s,unsigned cap){
    unsigned n=0;
    while(s[n]&&n<cap&&n<TFT_HUD_COLS){out[n]=s[n];++n;}
    while(n&&out[n-1]==' ')--n;
    out[n]=0;return n;
}
static bool same(const char *a,const char *b){return strcmp(a,b)==0;}
static void mode_style(const char*s,uint16_t*fg,uint16_t*bg){
    *fg=SUB;*bg=BAND;
    if(same(s,"GPS_TRACK")){*fg=GOOD;*bg=GREEN_DARK;}
    else if(same(s,"RECOVERY")){*fg=TEAL;*bg=TEAL_DARK;}
    else if(same(s,"WAIT_FIX")||same(s,"OUTAGE")){*fg=GOLD;*bg=AMBER_DARK;}
}
static void metric(unsigned x,unsigned y,const char*label,unsigned row,const char *suffix){
    panel(x,y,150,31,PANEL);
    text(x+8,y+4,label,1,SUB);
    char v[TFT_HUD_COLS+1];const char*s=current[row]+6;
    const char *end=suffix?strstr(s,suffix):NULL;
    unsigned n=slice(v,s,end?(unsigned)(end-s):TFT_HUD_COLS);
    unsigned sc=n*12u<=134u?2u:1u;
    text(x+8,y+14+(sc==1?3u:0u),v,sc,same(v,"--")?SUB:INK);
}
static void stat(unsigned x,unsigned w,const char*label,const char*value,uint16_t color,const char*age){
    panel(x,111,w,42,PANEL);
    text(x+8,117,label,1,SUB);
    unsigned n=(unsigned)strlen(value),sc=n*12u<=w-16u?2u:1u;
    text(x+8,age?128u:130u,value,sc,color);
    if(age)text(x+8,143,age,1,SUB);
}
static void live_tile(void){
    rect(0,0,HUD_W,HUD_H,NAVY);
    /* Header: brand, nav role and a fixed-width state chip. */
    rect(8,8,3,24,TEAL);
    text(17,8,"CE437 M3",2,INK);
    text(17,27,"NAV ECU / CAN",1,SUB);
    char mode[TFT_HUD_COLS+1];slice(mode,current[1]+6,TFT_HUD_COLS);
    uint16_t mode_fg,mode_bg;mode_style(mode,&mode_fg,&mode_bg);
    rect(157,8,155,27,LINE);rect(158,9,153,25,mode_bg);
    centered(158,15,153,mode,2,mode_fg);

    /* Hero: true mm/s to cm/s conversion is still the canonical formatter. */
    panel(8,43,304,62,BAND);
    text(16,49,"SPEED",1,TEAL);
    text(248,49,"20 HZ LOOP",1,SUB);
    char speed[TFT_HUD_COLS+1];const char*s=current[6]+6;
    const char *u=strstr(s," CM/S");
    slice(speed,s,u?(unsigned)(u-s):TFT_HUD_COLS);
    text(16,61,speed,5,same(speed,"--")?SUB:INK);
    text(230,77,"CM/S",2,SUB);

    /* Status cards. Invalid data inherits exactly the canonical row values. */
    char gps[TFT_HUD_COLS+1],age[TFT_HUD_COLS+1],can[TFT_HUD_COLS+1],wheel[TFT_HUD_COLS+1];
    s=current[2]+6;u=strstr(s," AGE ");
    slice(gps,s,u?(unsigned)(u-s):TFT_HUD_COLS);
    unsigned age_n=slice(age,u?u+1:"AGE --",TFT_HUD_COLS);
    /* The 26-col compatibility row can drop only the final S at UINT32_MAX
       with NO FIX; the card has room for the complete unit. */
    if(age_n&&age_n<TFT_HUD_COLS&&age[age_n-1]>='0'&&age[age_n-1]<='9'){
        age[age_n++]='S';age[age_n]=0;
    }
    s=current[3]+6;u=strstr(s," WHEEL ");
    slice(can,s,u?(unsigned)(u-s):TFT_HUD_COLS);
    slice(wheel,u?u+7:"--",TFT_HUD_COLS);
    stat(8,116,"GPS",gps,same(gps,"FIX")?GOOD:(same(gps,"--")?SUB:GOLD),age);
    stat(128,90,"CAN",can,same(can,"OK")?GOOD:(same(can,"--")?SUB:BAD),NULL);
    stat(222,90,"WHEEL",wheel,same(wheel,"OK")?GOOD:SUB,NULL);

    metric(8,158,"X / M",4," M");
    metric(162,158,"Y / M",5," M");
    metric(8,193,"YAW / MRAD",7," MRAD");
    metric(162,193,"COUNT",8,NULL);
    rect(8,228,304,1,LINE);
    char src[TFT_HUD_COLS+1];slice(src,current[9],TFT_HUD_COLS);
    text(8,232,src,1,GOLD);
    text(254,232,"CE437 M3",1,SUB);
}
static void splash_tile(void){
    rect(0,0,HUD_W,HUD_H,NAVY);
    rect(8,8,304,224,LINE);rect(9,9,302,222,NAVY);
    rect(17,17,36,4,TEAL);
    text(17,27,"CE437 / EMBEDDED SYSTEMS",1,SUB);
    centered(8,64,304,"CE437",5,INK);
    centered(8,110,304,"M3 NAV ECU",2,TEAL);
    centered(8,137,304,"LCD SELF-TEST",2,INK);
    static const uint16_t bars[]={0xf800,0x07e0,0x001f,0xffff,0xffe0,0x07ff,0xf81f,0};
    for(unsigned i=0;i<8u;i++){rect(24+i*34u,177,34,16,LINE);rect(25+i*34u,178,32,14,bars[i]);}
    centered(8,210,304,"STM32F407VET6",1,SUB);
}
static void latch(void){
    if(!pending)return;
    if(strcmp(current[1],latest[1]))mark_rect(157,8,155,27);
    if(strcmp(current[2],latest[2]))mark_rect(16,128,100,23);
    if(strcmp(current[3],latest[3])){mark_rect(136,130,74,14);mark_rect(230,130,74,14);}
    if(strcmp(current[4],latest[4]))mark_rect(16,172,134,14);
    if(strcmp(current[5],latest[5]))mark_rect(170,172,134,14);
    if(strcmp(current[6],latest[6]))mark_rect(16,61,210,35);
    if(strcmp(current[7],latest[7]))mark_rect(16,207,134,14);
    if(strcmp(current[8],latest[8]))mark_rect(170,207,134,14);
    if(strcmp(current[9],latest[9]))mark_rect(8,228,304,12);
    memcpy(current,latest,sizeof current);pending=false;
}
void tft_hud_init(void){
    phase=SPLASH;splash_done_ms=0;pending=false;
    tft_hud_format(NULL,current);memcpy(latest,current,sizeof current);
    mark_all();
}
void tft_hud_update(const tft_hud_snapshot_t *s){
    tft_hud_format(s,latest);pending=true;
}
void tft_hud_poll(uint32_t now_ms){
    if(!tft_ready())return;
    if(phase==SPLASH_HOLD){
#if CE437_TFT_SELFTEST
        return;
#else
        if((uint32_t)(now_ms-splash_done_ms)<1000u)return;
        phase=LIVE;latch();mark_all();
#endif
    }
    if(!dirty_count && phase==LIVE)latch();
    if(!dirty_count)return;
    /* The cursor progresses across dirty tiles independent of producer updates. */
    unsigned i=cursor;
    for(unsigned n=0;n<NT;n++,i=(i+1u)%NT){
        uint8_t bit=(uint8_t)(1u<<(i%8u));
        if(!(dirty[i/8u]&bit))continue;
        tile_x=(i%TX)*TILE;tile_y=(i/TX)*TILE;
        if(phase==SPLASH)splash_tile();else live_tile();
        if(tft_rect_begin((uint16_t)tile_x,(uint16_t)tile_y,TILE,TILE)&&
           tft_pixels(pixel,TILE*TILE)==TILE*TILE){
            dirty[i/8u]&=(uint8_t)~bit;--dirty_count;cursor=(i+1u)%NT;
            if(!dirty_count&&phase==SPLASH){phase=SPLASH_HOLD;splash_done_ms=now_ms;}
        }
        return; /* precisely one window / at most 256 RGB565 pixels per poll */
    }
}
