#include "can_protocol.h"
#include "wheel_rx.h"
#include "dr2d.h"
#include "local_origin.h"
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
static unsigned checks,failed;
#define CHECK(e) do{++checks;if(!(e)){++failed;fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#e);}}while(0)
static void codecs(void){
 uint8_t d[8];Wheel w={INT32_MIN,-1234,255,5},wr;wheel_encode(d,&w);
 CHECK(memcmp(d,(uint8_t[]){0,0,0,128,46,251,255,5},8)==0);
 CHECK(wheel_decode(0x100,8,d,&wr));CHECK(wr.count==INT32_MIN&&wr.speed==-1234&&wr.seq==255&&wr.flags==5);
 CHECK(!wheel_decode(0x200,8,d,&wr));CHECK(!wheel_decode(0x100,7,d,&wr));CHECK(!wheel_decode(0x100,8,NULL,&wr));
 Position p={INT32_MAX,INT32_MIN},pr;position_encode(d,&p);
 CHECK(memcmp(d,(uint8_t[]){255,255,255,127,0,0,0,128},8)==0);
 CHECK(position_decode(ID_POSITION,8,d,&pr));CHECK(pr.x==p.x&&pr.y==p.y);
 CHECK(!position_decode(ID_POSITION,9,d,&pr));CHECK(!position_decode(ID_NAV,8,d,&pr));
 Nav n={INT16_MIN,INT16_MAX,3,0xf8,0x42,255},nr;nav_encode(d,&n);
 CHECK(memcmp(d,(uint8_t[]){0,128,255,127,3,248,66,255},8)==0);
 CHECK(nav_decode(ID_NAV,8,d,&nr));CHECK(nr.yaw==n.yaw&&nr.speed==n.speed&&nr.mode==3&&nr.flags==248&&nr.seq==66&&nr.age==255);
 CHECK(!nav_decode(ID_NAV,0,d,&nr));CHECK(!nav_decode(ID_WHEEL,8,d,&nr));
}
static RxResult sendw(WheelRx *r,int32_t count,uint8_t seq,uint8_t flags,uint32_t t){
 Wheel w={count,100,seq,flags};return wheel_ingest(r,&w,t);
}
static void receiver(void){
 WheelRx r={0};CHECK(wheel_stale(&r,0));CHECK(sendw(&r,99,254,W_VALID|W_RESYNC,10)==RX_BASELINE);
 CHECK(!wheel_stale(&r,10)&&r.total==0);CHECK(sendw(&r,100,255,W_VALID|W_RESYNC,60)==RX_DELTA);
 CHECK(sendw(&r,101,0,W_VALID,110)==RX_DELTA&&r.total==2);
 CHECK(sendw(&r,105,2,W_VALID,160)==RX_DELTA&&r.total==6&&r.missing==1);
 CHECK(sendw(&r,106,2,W_VALID,200)==RX_IGNORED);CHECK(sendw(&r,104,1,W_VALID,250)==RX_IGNORED);
 CHECK(!wheel_stale(&r,359));CHECK(wheel_stale(&r,360));CHECK(sendw(&r,55,0,W_VALID,361)==RX_BASELINE&&r.total==6);
 CHECK(sendw(&r,56,1,W_VALID,410)==RX_DELTA&&r.total==7);CHECK(sendw(&r,0,0,W_VALID|W_RESYNC,450)==RX_BASELINE&&r.total==7);
 CHECK(sendw(&r,1,1,W_VALID,501)==RX_DELTA&&r.total==8);
 CHECK(sendw(&r,2,2,0,560)==RX_INVALID&&wheel_stale(&r,561));
 CHECK(sendw(&r,27,3,W_VALID,610)==RX_BASELINE&&r.total==8);
 CHECK(sendw(&r,-5,4,W_VALID,660)==RX_BASELINE&&r.total==8);
 WheelRx wrap={0};CHECK(sendw(&wrap,INT32_MAX,255,W_VALID,UINT32_MAX-10)==RX_BASELINE);
 CHECK(sendw(&wrap,INT32_MIN,0,W_VALID,39)==RX_DELTA&&wrap.total==1);
 CHECK(!wheel_stale(&wrap,238)&&wheel_stale(&wrap,239));
 CHECK(sendw(&wrap,INT32_MAX,1,W_VALID|W_DIRECTION,80)==RX_DELTA&&wrap.total==0);
 CHECK(sendw(&wrap,30000,2,W_VALID,130)==RX_BASELINE&&wrap.total==0);
}
static void integration(void){
 DrConfig c=dr_config_defaults();c.meters_per_count=.025;c.bias_dps=0;c.heading0_deg=0;c.calibration_confirmed=true;
 DrState s;DrOutput o;CHECK(dr_init(&s,&c));WheelRx r={0};
 DrInput in={.seq=1,.t_ms=100,.imu_ok=true,.gps_valid=true,.gps_age_ms=0};
 CHECK(sendw(&r,400,10,W_VALID,100)==RX_BASELINE);CHECK(dr_step(&s,&in,&o)&&o.positioned);
 in.mask=true;in.gps_age_ms=50;in.seq++;in.t_ms+=50;sendw(&r,401,11,W_VALID,150);in.enc_count=r.total;
 CHECK(dr_step(&s,&in,&o)&&o.mode==DR_OUTAGE&&fabs(o.x_m-.025)<1e-9);
 for(unsigned j=0;j<4;j++){in.seq++;in.t_ms+=50;in.gps_age_ms+=50;
   if(wheel_stale(&r,in.t_ms))s.chain_ok=false;
   CHECK(dr_step(&s,&in,&o)&&fabs(o.x_m-.025)<1e-9);
 }
 CHECK(!o.chain_ok&&wheel_stale(&r,in.t_ms));
 CHECK(sendw(&r,0,0,W_VALID|W_RESYNC,in.t_ms+50)==RX_BASELINE&&r.total==1);
 in.seq++;in.t_ms+=50;in.enc_count=r.total;in.gps_age_ms+=50;CHECK(dr_step(&s,&in,&o)&&fabs(o.x_m-.025)<1e-9);
 in.mask=false;in.seq++;in.t_ms+=50;in.lon_e7=100;in.gps_age_ms=0;
 CHECK(dr_step(&s,&in,&o)&&o.recovery&&fabs(o.pre_x_m-.025)<1e-9&&!o.pre_chain_ok&&o.x_m>1.0);
}
static void indoors(void){
 DrConfig c=dr_config_defaults();c.meters_per_count=.025;c.bias_dps=c.heading0_deg=0;
 DrState s;DrOutput o;CHECK(dr_init(&s,&c));DrInput i={.imu_ok=true,.enc_count=41,.mask=true,.gps_age_ms=DR_GPS_AGE_UNKNOWN};
 CHECK(!seed_local_origin(&s,&i,true));CHECK(dr_step(&s,&i,&o)&&!o.positioned);
 i.seq++;i.t_ms+=50;i.enc_count++;
 CHECK(!seed_local_origin(&s,&i,false));CHECK(seed_local_origin(&s,&i,true));CHECK(!s.have_used_fix);
 CHECK(dr_step(&s,&i,&o)&&o.positioned&&o.x_m==0&&!o.gps_used&&o.mode==DR_OUTAGE);
 i.seq++;i.t_ms+=50;i.enc_count++;CHECK(!seed_local_origin(&s,&i,true));
 CHECK(dr_step(&s,&i,&o)&&fabs(o.x_m-.025)<1e-9&&!o.recovery&&!o.gps_used);
}
int main(void){codecs();receiver();integration();indoors();printf("M3 protocol/RX/DR: %u checks, %u failed\n",checks,failed);return failed!=0;}
