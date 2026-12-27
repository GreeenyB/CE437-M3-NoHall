/* Real tft_f4ve.c + tft_hud.c; strict command/parameter sink and MMIO bank
   mock. Validates software behavior, not electrical waveform or LCD optics. */
#include "tft_f4ve.h"
#include "tft_hud.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

static volatile uint32_t ahb1,ahb3,bcr,btr,d[12],e[12];
volatile uint32_t *tft_test_reg32(uintptr_t a) {
    if(a==0x40023830u)return &ahb1;
    if(a==0x40023838u)return &ahb3;
    if(a==0xa0000000u)return &bcr;
    if(a==0xa0000004u)return &btr;
    assert(!(a&3u));
    if(a>=0x40020c00u&&a<0x40020c30u)return &d[(a-0x40020c00u)/4u];
    assert(a>=0x40021000u&&a<0x40021030u);
    return &e[(a-0x40021000u)/4u];
}

enum {CMD=0x60000000u,DATA=0x60080000u};
static unsigned init_pos;
static const uint16_t init_v[]={1,0x28,0x3a,0x55,0x36,0x28,0x11,0x29};
static const unsigned init_a[]={CMD,CMD,CMD,DATA,CMD,DATA,CMD,CMD};

static bool ready;
static unsigned command,params,phase,x0,x1,y0,y1,remaining,nwin,words;
static unsigned n160,n192,total_pixels;
static uint16_t coordv[4],fb[240][320], last_rgb[256];
void tft_test_write16(uintptr_t address,uint16_t value) {
    assert(address==CMD||address==DATA);
    if(!ready) {
        assert(init_pos<sizeof init_v/sizeof init_v[0]);
        assert(address==init_a[init_pos]&&value==init_v[init_pos]);++init_pos;return;
    }
    ++words;
    if(address==CMD) {
        assert(remaining==0u);
        if(command==0x2a||command==0x2b)assert(params==4u); /* rejects old 2-strobe framing */
        command=value;params=0;
        if(command==0x2a){assert(phase==0);phase=1;}
        else if(command==0x2b){assert(phase==1);phase=2;}
        else {
            assert(command==0x2c&&phase==2);phase=0;
            assert(x0<=x1&&y0<=y1&&x1<320u&&y1<240u);
            remaining=(x1-x0+1u)*(y1-y0+1u);++nwin;
            if(x1-x0+1u==160u&&y1==y0)++n160;
            if(x1-x0+1u==12u&&y1-y0+1u==16u)++n192;
        }
    } else if(command==0x2a||command==0x2b) {
        assert(params<4&&value<=0xffu);
        coordv[params++]=value;
        if(params==4u){
            unsigned start=(coordv[0]<<8)|coordv[1],end=(coordv[2]<<8)|coordv[3];
            if(command==0x2a){x0=start;x1=end;}else{y0=start;y1=end;}
        }
    } else {
        assert(command==0x2c&&remaining!=0u);
        unsigned w=x1-x0+1u, total=w*(y1-y0+1u), i=total-remaining;
        fb[y0+i/w][x0+i%w]=value;
        if(i<256u)last_rgb[i]=value;
        --remaining;++total_pixels;
    }
}
static void pin(const volatile uint32_t *p,unsigned n) {
    unsigned s=n*2u;
    assert(((p[0]>>s)&3u)==2u);
    assert(((p[2]>>s)&3u)==3u);
    assert(((p[3]>>s)&3u)==0u);
    assert(((p[1]>>n)&1u)==0u);
    assert(((p[8+n/8]>>(4u*(n%8)))&15u)==12u);
}
static void poll(uint32_t t){unsigned n=nwin,p=total_pixels;tft_hud_poll(t);assert(nwin<=n+1u&&remaining==0&&total_pixels-p<=256u);}
static void preview(const char *path,const char *name) {
    if(!path)return;
    char f[1024];assert(snprintf(f,sizeof f,"%s/%s.ppm",path,name)>0);
    FILE *p=fopen(f,"wb");assert(p);
    fputs("P6\n320 240\n255\n",p);
    for(unsigned y=0;y<240;y++)for(unsigned x=0;x<320;x++){
       uint16_t v=fb[y][x];unsigned a=(v>>11)&31u,b=(v>>5)&63u,c=v&31u;
       fputc((int)((a<<3)|(a>>2)),p);fputc((int)((b<<2)|(b>>4)),p);fputc((int)((c<<3)|(c>>2)),p);
    }
    assert(fclose(p)==0);
}
static uint16_t before[240][320],unknown[240][320];
static bool unchanged(unsigned x,unsigned y,unsigned w,unsigned h) {
    for(unsigned yy=y;yy<y+h;yy++)for(unsigned xx=x;xx<x+w;xx++)
       if(before[yy][xx]!=fb[yy][xx])return false;
    return true;
}
static void copy_before(void){memcpy(before,fb,sizeof before);}
static void check_idle(unsigned t){unsigned n=nwin;for(unsigned i=0;i<600;i++)poll(t+i);assert(nwin==n);}
static void render(unsigned t){for(unsigned i=0;i<600;i++)poll(t+i);}

int main(int argc,char **argv) {
    const char *out=argc>1?argv[1]:NULL;
    static const unsigned pd[]={14,15,0,1,8,9,10,13,4,5,7};
    ahb1=0x5;ahb3=0x10;bcr=1;
    tft_init(1000);
#ifndef TFT_TEST_SKIP_TIMING
    assert(bcr==0x1091u&&btr==0x0ff009f5u);
    assert(ahb1==0x1du&&ahb3==0x11u);
    for(unsigned i=0;i<sizeof pd/sizeof pd[0];i++)pin(d,pd[i]);
    for(unsigned i=7;i<=15;i++)pin(e,i);
#else
    (void)pd;(void)pin;
#endif
    assert(!tft_ready()&&!tft_rect_begin(0,0,1,1)&&!tft_solid(0,1));
    assert(!tft_poll(1099)&&init_pos==0);
    assert(!tft_poll(1100)&&init_pos==1);
    assert(!tft_poll(1249)&&init_pos==1);
    assert(!tft_poll(1250)&&init_pos==7);
    assert(!tft_poll(1399)&&init_pos==7);
    assert(!tft_poll(1400)&&init_pos==8);
    assert(!tft_poll(1449)&&tft_poll(1450)&&tft_ready());
    ready=true;

    unsigned n=words;
    /* Cross x byte boundary: 0x00ff..0x0100. Verify EXACT 11 strobes. */
    assert(tft_rect_begin(255,200,2,2));assert(words-n==11u);
    assert(x0==255&&x1==256&&y0==200&&y1==201&&remaining==4u);
    const uint16_t a[]={0x0000,0xffff,0xf800,0x07e0,0x001f};
    assert(!tft_pixels(NULL,4));assert(tft_pixels(a,5)==4u);
    assert(!memcmp(last_rgb,a,4*sizeof *a));
    assert(!tft_solid(0,1)&&remaining==0u);
    assert(fb[200][255]==0&&fb[200][256]==0xffff&&fb[201][255]==0xf800&&fb[201][256]==0x07e0);
    n=words;
    assert(!tft_rect_begin(319,239,2,1)&&!tft_rect_begin(0,240,1,1));
    assert(!tft_rect_begin(0,0,0,1)&&!tft_rect_begin(0,0,1,0)&&words==n);
    assert(tft_rect_begin(280,216,40,24));assert(x0==280&&x1==319&&y0==216&&y1==239);
    assert(tft_solid(0x1234,960)==256);
    assert(tft_solid(0x1234,960)==256);
    assert(tft_solid(0x1234,960)==256);
    assert(tft_solid(0x1234,960)==192);
    assert(!tft_solid(0,1)&&remaining==0u);
    assert(fb[239][319]==0x1234);

    nwin=n160=n192=words=total_pixels=0;
    tft_hud_init();
    tft_hud_snapshot_t nav={.mode_valid=true,.mode=0,.can_ok=true,
        .wheel_valid=true,.count=123,.speed_mm_s=500}; /* representative HOST data ONLY */
    tft_hud_update(&nav);
    for(unsigned i=0;i<300;i++)poll(2000);
    assert(nwin==300);
    preview(out,"00_SPLASH_HOST");
    for(unsigned i=0;i<600;i++)poll(2999);
    assert(nwin==300);
    poll(3000);
    render(3001);
    assert(nwin==600);
    preview(out,"01_WAIT_FIX_HOST");check_idle(5000);
    memcpy(unknown,fb,sizeof unknown);copy_before();

    /* Actual renderer changes only the COUNT-card dirty tiles. */
    nav.count++;
    unsigned last=nwin;
    tft_hud_update(&nav);render(6000);
    assert(nwin>last&&nwin<last+30);
    assert(unchanged(0,0,320,192)&&unchanged(0,192,160,48));
    assert(!unchanged(162,193,150,31));
    check_idle(7000);
    /* Latest snapshots arrive during a batch: progress cannot restart,
       newest value eventually draws, fixed geometry remains unchanged. */
    copy_before();
    for(unsigned i=0;i<80;i++){nav.count++;tft_hud_update(&nav);poll(8000+i);}
    render(8200);check_idle(9000);
    assert(unchanged(0,0,320,192));

    /* Render field edges at the protocol integer extremes. */
    nav.mode=1;nav.gps_fix=nav.gps_age_valid=nav.position_valid=nav.heading_valid=true;
    nav.gps_age_ms=UINT32_MAX;nav.speed_mm_s=INT16_MIN;nav.yaw_mrad=INT16_MIN;
    nav.x_mm=INT32_MIN;nav.y_mm=INT32_MAX;nav.count=INT32_MIN;
    tft_hud_update(&nav);render(10000);check_idle(11000);
    preview(out,"04_EXTREMES_HOST");
    copy_before();
    nav.mode=3;nav.gps_age_ms=700;nav.speed_mm_s=500;nav.yaw_mrad=260;
    nav.x_mm=7494;nav.y_mm=120;nav.count=310;
    tft_hud_update(&nav);render(12000);check_idle(13000);
    preview(out,"03_RECOVERY_HOST");
    assert(!unchanged(0,0,320,240));
    nav.mode=1;nav.gps_age_ms=200;nav.x_mm=5000;nav.y_mm=120;nav.yaw_mrad=20;
    tft_hud_update(&nav);render(14000);preview(out,"02_GPS_TRACK_HOST");
    /* A stale wheel/position/yaw must erase all old glyphs. Restoring the
       same original snapshot must recreate its exact original framebuffer. */
    nav.can_ok=nav.wheel_valid=nav.position_valid=nav.heading_valid=nav.gps_fix=nav.gps_age_valid=false;
    nav.mode=0;tft_hud_update(&nav);render(15000);preview(out,"05_STALE_HOST");
    nav.can_ok=nav.wheel_valid=true;nav.count=123;nav.speed_mm_s=500;
    tft_hud_update(&nav);render(16000);check_idle(17000);
    assert(!memcmp(unknown,fb,sizeof unknown));
    printf("TFT DRIVER TRACE PASS: real driver + premium tiled HUD, %u complete windows, %u pixels, %u strobes; changed-only update.\n",nwin,total_pixels,words);
    return 0;
}
