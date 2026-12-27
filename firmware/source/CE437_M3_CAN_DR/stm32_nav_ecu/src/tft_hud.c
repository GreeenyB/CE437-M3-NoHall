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

typedef enum {CLEAR_SPLASH,SPLASH_TITLE,SPLASH_BARS,SPLASH_HOLD,CLEAR_HUD,SHOW_HUD} phase_t;
static phase_t phase;
static unsigned clear_step,splash_char,bar_step,scan_cell;
static uint32_t splash_done_ms;
static bool hud_pending;
static tft_hud_rows_t wanted,shown;
static uint16_t wanted_color[TFT_HUD_ROWS],shown_color[TFT_HUD_ROWS][TFT_HUD_COLS];
static uint16_t pixels[CELL_X*CELL_Y];

static bool solid(uint16_t x,uint16_t y,uint16_t w,uint16_t h,uint16_t color)
{
    uint32_t n=(uint32_t)w*h;
    if(n>CELL_X*CELL_Y||!tft_rect_begin(x,y,w,h)) return false;
    return tft_solid(color,n)==n;
}
static bool draw_cell(uint16_t x,uint16_t y,char c,uint16_t fg)
{
    for(unsigned yy=0; yy<CELL_Y; yy++) {
        uint8_t bits=glyph(c,yy/2u);
        for(unsigned xx=0;xx<CELL_X;xx++) {
            unsigned bit=xx/2u;
            pixels[yy*CELL_X+xx]=(bit<5u&&(bits&(1u<<(4u-bit))))?fg:BG;
        }
    }
    if(!tft_rect_begin(x,y,CELL_X,CELL_Y)) return false;
    return tft_pixels(pixels,CELL_X*CELL_Y)==CELL_X*CELL_Y;
}

static void choose_colors(const tft_hud_snapshot_t *s)
{
    for(unsigned i=0;i<TFT_HUD_ROWS;i++) wanted_color[i]=FG;
    wanted_color[0]=CYAN;
    wanted_color[9]=MUTED;
    if(!s) {
        wanted_color[1]=MUTED;wanted_color[2]=MUTED;wanted_color[3]=MUTED;
        return;
    }
    wanted_color[1]=!s->mode_valid?MUTED:(s->mode==1u?GREEN:AMBER);
    wanted_color[2]=s->gps_fix?GREEN:AMBER;
    wanted_color[3]=s->can_ok?GREEN:RED;
}
void tft_hud_init(void)
{
    phase=CLEAR_SPLASH;clear_step=splash_char=bar_step=scan_cell=0;
    memset(shown,'\0',sizeof shown);
    memset(shown_color,0,sizeof shown_color);
    tft_hud_format(NULL,wanted);
    choose_colors(NULL);
    hud_pending=true;
}
void tft_hud_update(const tft_hud_snapshot_t *s)
{
    tft_hud_format(s,wanted);
    choose_colors(s);
    hud_pending=true;
}
void tft_hud_poll(uint32_t now_ms)
{
    /* The driver is write-only; ready means initialization writes issued,
       not panel identity or optical validation. */
    if(!tft_ready()) return;
    if(phase==CLEAR_SPLASH||phase==CLEAR_HUD) {
        uint16_t x=(uint16_t)((clear_step%2u)*STRIP);
        uint16_t y=(uint16_t)(clear_step/2u);
        if(solid(x,y,STRIP,1u,BG)&&++clear_step==HUD_H*2u) {
            clear_step=0;
            phase=(phase==CLEAR_SPLASH)?SPLASH_TITLE:SHOW_HUD;
        }
        return;
    }
    if(phase==SPLASH_TITLE) {
        static const char title[]="CE437 M3";
        static const char sub[]="LCD SELF-TEST";
        unsigned n1=sizeof title-1u,n2=sizeof sub-1u;
        unsigned j=splash_char<n1?splash_char:splash_char-n1;
        unsigned count=splash_char<n1?n1:n2;
        char c=splash_char<n1?title[j]:sub[j];
        uint16_t x=(uint16_t)((HUD_W-count*CELL_X)/2u+j*CELL_X);
        uint16_t y=(uint16_t)(splash_char<n1?34u:61u);
        if(draw_cell(x,y,c,splash_char<n1?CYAN:FG)&&++splash_char==n1+n2)
            phase=SPLASH_BARS;
        return;
    }
    if(phase==SPLASH_BARS) {
        static const uint16_t bars[5]={RED,GREEN,0x001Fu,FG,AMBER};
        unsigned band=bar_step/20u,dy=(bar_step%20u)*3u;
        if(solid((uint16_t)(20u+56u*band),(uint16_t)(110u+dy),56u,3u,bars[band])
                &&++bar_step==100u) {
            phase=SPLASH_HOLD;splash_done_ms=now_ms;
        }
        return;
    }
    if(phase==SPLASH_HOLD) {
        #if !CE437_TFT_SELFTEST
        if((uint32_t)(now_ms-splash_done_ms)>=1000u) {phase=CLEAR_HUD;clear_step=0;}
#endif
        return;
    }
    /* One changed character per call; rotating cursor prevents a frequently
       changing top row from starving lower rows. 260 comparisons max. */
    if(!hud_pending) return;
    const unsigned cells=TFT_HUD_ROWS*TFT_HUD_COLS;
    for(unsigned i=0;i<cells;i++) {
        unsigned at=scan_cell;
        scan_cell=(scan_cell+1u)%cells;
        unsigned r=at/TFT_HUD_COLS,c=at%TFT_HUD_COLS;
        if(shown[r][c]==wanted[r][c]&&shown_color[r][c]==wanted_color[r]) continue;
        if(draw_cell((uint16_t)(ROW_X+c*CELL_X),(uint16_t)(ROW_Y+r*ROW_PITCH),
                    wanted[r][c],wanted_color[r])) {
            shown[r][c]=wanted[r][c];shown_color[r][c]=wanted_color[r];
        }
        return;
    }
    hud_pending=false;
}
