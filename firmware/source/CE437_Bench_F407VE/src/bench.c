#include "bench.h"

static int hex(char c) {
    if (c >= '0' && c <= '9') return c-'0';
    if (c >= 'A' && c <= 'F') return c-'A'+10;
    if (c >= 'a' && c <= 'f') return c-'a'+10;
    return -1;
}
static bool digit(char c) { return c >= '0' && c <= '9'; }
/* ddmm.mmmm / dddmm.mmmm -> signed decimal degrees x 10^7.
   Keep seven fractional minute digits (more precision than E7 needs). */
static bool coord(const char *p, const char *hem, bool lon, int32_t *res) {
    unsigned nd = lon ? 3u : 2u, deg=0, whole=0, frac=0, scale=1000000u;
    for (unsigned i=0; i<nd; i++) { if (!digit(*p)) return false; deg=deg*10u+(unsigned)(*p++-'0'); }
    for (unsigned i=0; i<2; i++) { if (!digit(*p)) return false; whole=whole*10u+(unsigned)(*p++-'0'); }
    bool any_nonzero=false;
    if (*p == '.') {
        p++;
        if (!digit(*p)) return false;
        while (digit(*p)) {
            unsigned d=(unsigned)(*p++-'0');
            if (d) any_nonzero=true;
            frac+=d*scale; scale/=10u;
        }
    }
    unsigned max=lon ? 180u : 90u;
    if (*p || whole>=60u || deg>max || (deg==max && (whole || any_nonzero))) return false;
    if (!hem[0] || hem[1] || (hem[0]!=(lon?'E':'N') && hem[0]!=(lon?'W':'S'))) return false;
    unsigned mag=deg*10000000u+(whole*10000000u+frac+30u)/60u;
    *res=(hem[0]=='W' || hem[0]=='S') ? -(int32_t)mag : (int32_t)mag;
    return true;
}
static void parse(Gps *g, uint32_t now) {
    /* input excludes '$' and line ending; commas preserved until checksum verified */
    char *p=g->line, *star=p; unsigned sum=0u;
    while (*star && *star!='*') sum^=(uint8_t)*star++;
    if (!*star || !star[1] || !star[2] || star[3] || hex(star[1])<0 || hex(star[2])<0 ||
        sum!=(unsigned)(hex(star[1])*16+hex(star[2]))) { ++g->bad; return; }
    *star=0;
    char *f[7]={p}; unsigned fields=1;
    while (*p && fields<7u) { if (*p++==',') { p[-1]=0; f[fields++]=p; } }
    while (*p && *p!=',') p++;
    *p=0;
    const char *id=f[0];
    if (!(id[0]=='G' && (id[1]=='P' || id[1]=='N') && id[2]=='R' && id[3]=='M' && id[4]=='C' && !id[5])) return;
    ++g->rmc;
    if(fields<3u || !f[2][0] || f[2][1]) {++g->bad;return;}
    if(f[2][0]=='V') {g->active=false;return;}
    int32_t lat,lon;
    if(f[2][0]!='A' || fields<7u || !coord(f[3],f[4],false,&lat) || !coord(f[5],f[6],true,&lon)) {++g->bad;return;}
    g->lat_e7=lat;g->lon_e7=lon;g->last_fix_ms=now;g->ever=true;g->active=true;
}
void gps_feed(Gps *g,uint8_t c,uint32_t now) {
    ++g->bytes;
    if(c=='$') {g->collecting=true;g->n=0;return;}
    if(!g->collecting) return;
    if(c=='\r' || c=='\n') {g->line[g->n]=0;g->collecting=false;parse(g,now);return;}
    if(c<32u || c>126u || g->n>=GPS_LINE_CAP-1u) {g->collecting=false;++g->bad;return;}
    g->line[g->n++]=(char)c;
}
bool gps_fresh(const Gps *g,uint32_t now) {return g->ever && g->active && now-g->last_fix_ms<=GPS_FRESH_MS;}
int32_t wheel_delta(uint16_t prev,uint16_t now,bool ab) {
    uint32_t d=(uint16_t)(now-prev);
    return (ab && d>=32768u) ? (int32_t)d-65536 : (int32_t)d;
}
int32_t gyro_mdps(int16_t raw) {
    int32_t scaled=(int32_t)raw*1000;return (scaled+(scaled<0?-65:65))/131;
}
typedef struct {char *p;size_t n,cap;bool fail;} Out;
static void ch(Out *o,char c){if(o->n+1u>=o->cap){o->fail=true;return;}o->p[o->n++]=c;}
static void u(Out *o,uint32_t n) {
    char rev[10];unsigned i=0;
    do {rev[i++]=(char)('0'+n%10u);n/=10u;} while(n);
    while(i)ch(o,rev[--i]);
}
static void si(Out *o,int32_t n){if(n<0){ch(o,'-');u(o,0u-(uint32_t)n);}else u(o,(uint32_t)n);}
size_t bench_csv(char *dst,size_t cap,const Sample *s,const Gps *g) {
    if(!dst || !cap) return 0;
    bool valid=gps_fresh(g,s->t_ms);
    Out o={dst,0,cap,false};
    u(&o,s->seq);ch(&o,',');u(&o,s->t_ms);ch(&o,',');si(&o,s->enc_count);ch(&o,',');
    u(&o,s->imu_ok);ch(&o,',');if(s->imu_ok)si(&o,s->gz_raw);ch(&o,',');if(s->imu_ok)si(&o,gyro_mdps(s->gz_raw));ch(&o,',');
    u(&o,valid);ch(&o,',');if(g->ever)u(&o,s->t_ms-g->last_fix_ms);ch(&o,',');
    if(valid)si(&o,g->lat_e7);
    ch(&o,',');if(valid)si(&o,g->lon_e7);ch(&o,',');u(&o,0);ch(&o,',');
    u(&o,g->bad);ch(&o,',');u(&o,s->gps_rx_err);ch(&o,',');u(&o,s->imu_err);ch(&o,',');u(&o,g->bytes);ch(&o,',');u(&o,g->rmc);
    if(o.fail){dst[0]=0;return 0;} dst[o.n]=0;return o.n;
}
