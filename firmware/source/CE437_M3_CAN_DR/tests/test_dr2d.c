#include "dr2d.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static unsigned checks;
#define T(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %s:%d: %s\n",__FILE__,__LINE__,#x);exit(1);}}while(0)
#define NEAR(x,y,tol) T(fabs((x)-(y))<=(tol))
static DrConfig config(void){
    DrConfig c=dr_config_defaults();c.meters_per_count=.01;c.bias_dps=0;c.heading0_deg=0;
    c.quadrature=true;c.calibration_confirmed=true;return c;
}
static DrInput base(uint32_t j,uint32_t tick,int32_t count){
    return (DrInput){.seq=j,.t_ms=tick,.enc_count=count,.imu_ok=true,.gps_valid=false,.gps_age_ms=DR_GPS_AGE_UNKNOWN};
}
static DrInput fix(DrInput i,uint32_t age,int32_t lat,int32_t lon){
    i.gps_valid=true;i.gps_age_ms=age;i.lat_e7=lat;i.lon_e7=lon;return i;
}
static DrOutput step(DrState*s,DrInput i){
    DrOutput o;T(dr_step(s,&i,&o));return o;
}
static void straight_recovery(void){
    DrState s;DrConfig c=config();T(dr_init(&s,&c));
    DrOutput o=step(&s,base(1,50,5));T(o.mode==DR_WAIT_FIX&&!o.positioned&&!o.gps_used);
    o=step(&s,fix(base(2,100,10),0,100000000,1050000000));
    T(o.mode==DR_GPS_TRACK&&o.gps_used&&o.positioned);NEAR(o.x_m,0,1e-9);
    o=step(&s,fix(base(3,150,15),50,100000000,1050000000));
    T(!o.gps_used&&!o.gps_new&&o.quality==DR_HEURISTIC);NEAR(o.x_m,.05,1e-9);
    DrInput i=fix(base(4,200,20),100,100000000,1050000000);i.mask=true;
    o=step(&s,i);T(o.mode==DR_OUTAGE&&o.gps_fresh&&!o.gps_used);NEAR(o.x_m,.10,1e-9);
    i=fix(base(5,250,25),0,100000000,1050000010);i.mask=true;
    o=step(&s,i);T(o.mode==DR_OUTAGE&&o.gps_new&&!o.gps_used);
    o=step(&s,fix(base(6,300,30),50,100000000,1050000010));
    T(o.mode==DR_OUTAGE&&!o.gps_used&&!o.gps_new);
    o=step(&s,fix(base(7,350,35),0,100000000,1050000040));
    T(o.mode==DR_RECOVERY&&o.gps_used&&o.recovery&&o.pre_chain_ok);
    T(o.outage_ms==150&&o.since_anchor_ms==250);
    NEAR(o.pre_x_m,.25,1e-9);NEAR(o.pre_y_m,0,1e-9);
    NEAR(o.x_m,6371000*cos(10*DR_PI/180)*.000004*DR_PI/180,1e-7);
    NEAR(o.recovery_innovation_m,fabs(o.x_m-o.pre_x_m),1e-9);
    T(o.pre_uncertainty_known&&o.pre_uncertainty_m>c.gps_nominal_m);
    NEAR(o.uncertainty_m,c.gps_nominal_m,1e-9);
    double recovered_x=o.x_m;
    o=step(&s,fix(base(8,400,40),50,100000000,1050000040));
    T(o.mode==DR_GPS_TRACK&&!o.recovery&&!o.gps_used);
    NEAR(o.x_m,recovered_x+.05,1e-9);T(!o.pre_uncertainty_known);
}
static void turns(void){
    DrConfig c=config();DrState s;T(dr_init(&s,&c));
    DrInput i=fix(base(0,0,0),0,0,0);i.gz_mdps=90000;step(&s,i);
    DrOutput o={0};
    for(unsigned j=1;j<=20;j++){
        i=base(j,j*50,5*(int32_t)j);i.gz_mdps=90000;o=step(&s,i);
    }
    NEAR(o.yaw_rad,DR_PI/2,1e-9);
    NEAR(o.x_m,2/DR_PI,.001);NEAR(o.y_m,2/DR_PI,.001);
    c.gyro_sign=-1;T(dr_init(&s,&c));
    i=fix(base(0,0,0),0,0,0);i.gz_mdps=90000;step(&s,i);
    for(unsigned j=1;j<=20;j++){i=base(j,j*50,5*(int32_t)j);i.gz_mdps=90000;o=step(&s,i);}
    NEAR(o.yaw_rad,-DR_PI/2,1e-9);NEAR(o.y_m,-2/DR_PI,.001);
    c=config();c.heading0_deg=90;c.bias_dps=.5;T(dr_init(&s,&c));
    i=fix(base(0,0,0),0,0,0);i.gz_mdps=500;step(&s,i);
    i=base(1,50,-5);i.gz_mdps=500;o=step(&s,i);
    NEAR(o.x_m,0,1e-9);NEAR(o.y_m,-.05,1e-9);
    c.quadrature=false;T(dr_init(&s,&c));
    step(&s,fix(base(0,0,0),0,0,0));o=step(&s,base(1,50,-1));
    T((o.flags&DR_F_WHEEL_BAD)&&(o.flags&DR_F_FWD_ONLY)&&!o.chain_ok);
}
static void gaps_and_quality(void){
    DrConfig c=config();DrState s;T(dr_init(&s,&c));
    step(&s,fix(base(10,100,0),0,0,0));
    DrOutput o=step(&s,base(12,200,10));T(o.mode==DR_OUTAGE&&!o.heading_ok&&!(o.uncertainty_known));
    T((o.flags&DR_F_TIME_GAP)&&(o.flags&DR_F_HEADING_LOST));NEAR(o.x_m,0,1e-9);
    o=step(&s,fix(base(13,250,15),0,0,10));
    T(o.recovery&&o.gps_used&&!o.pre_chain_ok&&!o.pre_uncertainty_known);
    T(o.uncertainty_known&&o.quality==DR_GPS_ANCHOR&&!o.heading_ok);
    o=step(&s,base(14,300,20));T(o.quality==DR_DEGRADED&&!o.uncertainty_known);
    DrState old=s;DrInput bad=base(14,300,20);T(!dr_step(&s,&bad,&o));T(s.prev.seq==old.prev.seq);
    bad=base(15,5,0);T(!dr_step(&s,&bad,&o));T(s.prev.t_ms==old.prev.t_ms);
    T(dr_init(&s,&c));step(&s,fix(base(0,0,0),0,0,0));
    bad=base(1,50,5);bad.imu_ok=false;o=step(&s,bad);T((o.flags&DR_F_IMU_BAD)&&!o.heading_ok);
    T(dr_init(&s,&c));step(&s,fix(base(0,0,0),0,0,0));
    o=step(&s,base(1,50,INT32_MAX));T((o.flags&DR_F_WHEEL_BAD)&&o.heading_ok&&!o.chain_ok);
    T(dr_init(&s,&c));step(&s,fix(base(0,0,0),0,0,0));
    o=step(&s,base(1,50,1000));T(!o.chain_ok&&!o.wheel_delta_ok);
    c.calibration_confirmed=false;T(dr_init(&s,&c));step(&s,fix(base(0,0,0),0,0,0));
    o=step(&s,base(1,50,5));T((o.flags&DR_F_UNCALIBRATED)&&o.quality==DR_DEGRADED&&o.chain_ok);
}
static void gps_edges(void){
    DrConfig c=config();DrState s;T(dr_init(&s,&c));
    DrOutput o=step(&s,fix(base(0,1000,0),251,0,0));T(o.gps_fresh&&o.gps_new&&!o.gps_used&&!o.positioned&&!o.gps_xy_known);
    o=step(&s,fix(base(1,1050,0),301,0,0));T(!o.gps_new&&!o.gps_used);
    o=step(&s,fix(base(2,1100,0),0,0,1799999990));T(o.gps_used);
    o=step(&s,fix(base(3,1150,0),0,0,-1799999990));
    T(o.gps_used);NEAR(o.x_m,6371000*.000002*DR_PI/180,1e-7);
    o=step(&s,fix(base(4,1200,0),0,0,0));T(o.mode==DR_OUTAGE&&!o.gps_used&&(o.flags&DR_F_GPS_REJECT));
    o=step(&s,fix(base(5,1250,0),2501,0,1799999990));T((o.flags&DR_F_GPS_STALE)&&!o.gps_fresh);
    T(dr_init(&s,&c));step(&s,fix(base(UINT32_MAX,UINT32_MAX-20,0),0,0,0));
    o=step(&s,fix(base(0,29,5),50,0,0));
    T(o.gps_fresh&&!o.gps_used&&!o.gps_new&&o.chain_ok);NEAR(o.x_m,.05,1e-9);
    o=step(&s,fix(base(1,79,10),0,0,12));T(o.gps_new&&o.gps_used);
    /* Cached fix first appearing just after unmask but with arrival <= last masked row. */
    T(dr_init(&s,&c));step(&s,fix(base(0,0,0),0,0,0));
    DrInput i=base(1,50,5);i.mask=true;step(&s,i);
    o=step(&s,fix(base(2,100,10),50,0,5));T(o.gps_new&&!o.gps_used&&o.mode==DR_OUTAGE);
    o=step(&s,fix(base(3,150,15),0,0,10));T(o.recovery&&o.gps_used);
    c=config();c.meters_per_count=0;T(!dr_init(&s,&c));
    c=config();c.bias_dps=NAN;T(!dr_init(&s,&c));
}
int main(void){straight_recovery();turns();gaps_and_quality();gps_edges();printf("PASS: %u M2 C checks\n",checks);return 0;}

