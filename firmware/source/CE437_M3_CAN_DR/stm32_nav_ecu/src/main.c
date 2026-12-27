/* Navigation ECU: authoritative 20 Hz sample = locally timestamped estimator update.
   No UART RX on USART2, no motor output, no writes to the GPS. */
#include "bench.h"
#include "hw.h"
#include "bxcan.h"
#include "wheel_rx.h"
#include "dr2d.h"
#include "m3_config.h"
#include "local_origin.h"
#include <limits.h>
#if CE437_TFT_PROFILE_F4VE_V2_J1
#include "tft_f4ve.h"
#include "tft_hud.h"
#endif
#define PERIOD 50u
#define HEADER "seq,t_ms,enc_count,speed_mm_s,can_stale,imu_ok,gps_valid,mode,x_mm,y_mm,yaw_mrad,unc_cm,gps_used,recovery,flags,gz_mdps"
static Gps gps;
static WheelRx wheel;
static DrState nav;
typedef struct {char s[196];unsigned n;bool fail;} Row;
static void ch(Row *r,char c){if(r->n+1<sizeof r->s)r->s[r->n++]=c;else r->fail=true;}
static void txt(Row *r,const char *s){while(*s)ch(r,*s++);}
static void num(Row *r,uint32_t v){char b[10];unsigned n=0;do{b[n++]=(char)('0'+v%10u);v/=10;}while(v);while(n)ch(r,b[--n]);}
static void signum(Row *r,int32_t v){if(v<0){ch(r,'-');num(r,0u-(uint32_t)v);}else num(r,(uint32_t)v);}
static void u(Row *r,uint32_t v){ch(r,',');num(r,v);}
static void i(Row *r,int32_t v){ch(r,',');signum(r,v);}
static void blank_or(Row *r,bool ok,int32_t v){ch(r,',');if(ok)signum(r,v);}
static void emit(Row *r){if(r->fail){log_line("#ROW_OVERFLOW");return;}r->s[r->n]='\0';log_line(r->s);}
static int32_t scaled(double v,double scale){
 double x=v*scale;if(x>=INT32_MAX)return INT32_MAX;if(x<=INT32_MIN)return INT32_MIN;
 return (int32_t)(x+(x<0?-.5:.5));
}
static bool mask_at(uint32_t now,uint32_t anchor,bool anchored,bool *done){
#if M3_GPS_MASK_MS > 0
 if(!anchored||*done)return false;
 uint32_t e=now-anchor;
 if(e<M3_GPS_MASK_DELAY_MS)return false;
 if(e-M3_GPS_MASK_DELAY_MS<M3_GPS_MASK_MS)return true;
 *done=true; /* don't re-mask on millis wrap */
#else
 (void)now;(void)anchor;(void)anchored;(void)done;
#endif
 return false;
}
int main(void){
 hw_init();
 DrConfig cfg=dr_config_defaults();cfg.meters_per_count=M3_MM_PER_COUNT/1000.0;
 cfg.bias_dps=M3_GYRO_BIAS_DPS;cfg.heading0_deg=M3_HEADING0_DEG;cfg.calibration_confirmed=M3_CALIBRATED!=0;
 if(!dr_init(&nav,&cfg)){log_line("#BAD_DR_CONFIG");for(;;){}}
 bool can=can_begin(),imu=false,started=false,mask_done=false,anchored=false,discontinuity=false;
 uint32_t can_try=millis(),imu_try=0,woke=0,last=millis(),seq=0,last_header=millis(),last_diag=millis(),anchor=0;
 uint8_t addr=0,c;
 log_line("#M3,F407,HSI16,UART115200; no hardware measurement is preloaded");
 if(M3_LOCAL_ORIGIN)log_line("#ORIGIN,LOCAL_ORIGIN; assumed heading; raw GPS logged but NOT used by DR");
 log_line(HEADER);
#if CE437_TFT_PROFILE_F4VE_V2_J1
 /* This profile drives ONLY verified F4VE V2 J1-style FSMC pins.
    Software command writes are not optical confirmation of LCD operation. */
 log_line("#TFT,F4VE_V2_J1,FSMC16,HSI16; verify LCD splash visually");
 tft_init(millis());
 tft_hud_init();
 uint32_t last_tft=millis()-250u;
#endif
 for(;;){
  while(gps_pop(&c)){
    /* Optional evidence: checksum-bearing raw NMEA from this receiver as comment rows. */
    if((c=='\r'||c=='\n')&&gps.collecting&&gps.n>=5&&gps.line[2]=='R'&&gps.line[3]=='M'&&gps.line[4]=='C'){
      Row r={0};txt(&r,"#NMEA,$");for(unsigned k=0;k<gps.n;k++)ch(&r,gps.line[k]);emit(&r);
    }
    gps_feed(&gps,c,millis());
  }
  uint32_t now=millis();
  if(!can&&now-can_try>=1000u){can_try=now;can=can_begin();}
  if(can){
   if(can_service()){wheel.active=false;discontinuity=true;}
   Wheel w;
   while(can_wheel(&w)){
    RxResult e=wheel_ingest(&wheel,&w,millis());
    if(e==RX_BASELINE||e==RX_INVALID)discontinuity=true;
   }
  }
  if(!imu&&now>=100u&&(!started||now-imu_try>=1000u)){
   imu_try=now;started=true;imu=imu_begin(&addr);woke=millis();
  }
  now=millis();uint32_t due=(now-last)/PERIOD;
  if(!due){
#if CE437_TFT_PROFILE_F4VE_V2_J1
    /* Navigation/CAN/GPS always serviced first. Only one small display
       operation per idle pass; don't start one in the last 5 ms before nav tick. */
    if(now-last < PERIOD-5u && tft_poll(now)) tft_hud_poll(now);
#endif
    continue;
  }
  last+=due*PERIOD;seq+=due;
  bool stale=wheel_stale(&wheel,now);
  int16_t raw=0;bool imu_ok=imu&&now-woke>=100u&&imu_z(addr,&raw);
  if(imu&&now-woke>=100u&&!imu_ok){imu=false;imu_try=millis();}
  if(nav.positioned&&(stale||discontinuity))nav.chain_ok=false;
  discontinuity=false;
  DrInput in={.seq=seq,.t_ms=now,.enc_count=wheel.total,.imu_ok=imu_ok,.gz_mdps=gyro_mdps(raw),
      .gps_valid=gps.ever&&gps.active,.mask=mask_at(now,anchor,anchored,&mask_done),
      .gps_age_ms=gps.ever?now-gps.last_fix_ms:DR_GPS_AGE_UNKNOWN,.lat_e7=gps.lat_e7,.lon_e7=gps.lon_e7};
  bool raw_fix=gps_fresh(&gps,now);
  if(M3_LOCAL_ORIGIN){
    in.gps_valid=false;in.gps_age_ms=DR_GPS_AGE_UNKNOWN;in.mask=true;
    seed_local_origin(&nav,&in,!stale);
  }
  DrOutput o;
  if(!dr_step(&nav,&in,&o)){log_line("#DR_INPUT_REJECT");continue;}
  if(!anchored&&o.gps_used){anchored=true;anchor=now;}
  Position p={scaled(o.x_m,1000),scaled(o.y_m,1000)};
  unsigned f=(o.positioned?1u:0u)|(o.heading_ok?2u:0u)|(raw_fix?4u:0u)|(o.gps_used?8u:0u)|
    (stale?16u:0u)|(imu_ok?32u:0u)|(o.recovery?64u:0u)|
    ((!o.chain_ok||!cfg.calibration_confirmed||stale)?128u:0u);
  uint32_t age=gps.ever?(now-gps.last_fix_ms)/100u:255u;
  Nav n={(int16_t)scaled(o.yaw_rad,1000),stale?0:wheel.speed,(uint8_t)o.mode,(uint8_t)f,(uint8_t)seq,
         (uint8_t)(age>=255?255:age)};
  if(can)can_nav_pair(&p,&n);
#if CE437_TFT_PROFILE_F4VE_V2_J1
  if(now-last_tft>=250u){
    last_tft=now;
    /* Local F407 estimator snapshot, not the ESP32 network payload.
       Count is normalized wheel.total; the source label NoHall/PWM is
       the selected project profile, not a signal type measured by CAN. */
    const tft_hud_snapshot_t s={
      .t_ms=now,.gps_age_ms=gps.ever?now-gps.last_fix_ms:0u,
      .x_mm=p.x,.y_mm=p.y,.count=wheel.total,.speed_mm_s=n.speed,.yaw_mrad=n.yaw,
      .mode=n.mode,.can_ok=can&&!stale,.wheel_valid=can&&!stale,
      .position_valid=o.positioned,.heading_valid=o.heading_ok,
      .gps_fix=raw_fix,.gps_age_valid=gps.ever,.mode_valid=true
    };
    tft_hud_update(&s);
  }
#endif
  if(now-last_header>=5000u){last_header=now;log_line(HEADER);}
  Row r={0};num(&r,seq);u(&r,now);i(&r,wheel.total);i(&r,n.speed);u(&r,stale);u(&r,imu_ok);
  u(&r,raw_fix);u(&r,n.mode);blank_or(&r,o.positioned,p.x);blank_or(&r,o.positioned,p.y);
  blank_or(&r,o.heading_ok,n.yaw);blank_or(&r,o.uncertainty_known,scaled(o.uncertainty_m,100));
  u(&r,o.gps_used);u(&r,o.recovery);u(&r,(unsigned)o.flags|(stale?(1u<<12):0)|(M3_LOCAL_ORIGIN?(1u<<13):0));
  blank_or(&r,imu_ok,in.gz_mdps);emit(&r);
  if(o.recovery){
    Row e={0};txt(&e,"#REC");u(&e,now);i(&e,scaled(o.pre_x_m,1000));i(&e,scaled(o.pre_y_m,1000));
    i(&e,scaled(o.gps_x_m,1000));i(&e,scaled(o.gps_y_m,1000));u(&e,o.pre_chain_ok);emit(&e);
  }
  if(now-last_diag>=1000u){
    last_diag=now;Row d={0};txt(&d,"#DIAG");u(&d,now);u(&d,cs.rx);u(&d,cs.tx_pair);u(&d,cs.tx_ok);
    u(&d,cs.tx_fail);u(&d,cs.tx_skip);u(&d,cs.fifo_overrun);u(&d,cs.boff_seen);u(&d,wheel.missing);
    u(&d,wheel.rebase);u(&d,wheel.ignored);u(&d,gps.bytes);u(&d,gps.rmc);u(&d,gps.bad);u(&d,gps_faults());emit(&d);
  }
 }
}
