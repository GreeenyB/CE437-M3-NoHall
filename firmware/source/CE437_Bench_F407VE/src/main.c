#include "bench.h"
#include "hw.h"
#include <limits.h>
#ifndef ENC_AB
#define ENC_AB 0
#endif
#define PERIOD_MS 50u
static Gps gps;
int main(void){
    hw_init();log_line(BENCH_CSV_HEADER);
    uint8_t addr=0,c;bool imu=false,attempted=false;
    uint32_t tried=0,woke=0,last=millis(),seq=0,imu_errors=0;
    uint16_t prev=wheel_count();int32_t count=0;
    for(;;){
        while(gps_pop(&c))gps_feed(&gps,c,millis());
        uint32_t now=millis();
        if(!imu && now>=100u && (!attempted || now-tried>=1000u)){
            attempted=true;tried=now;imu=imu_begin(&addr);woke=millis();if(!imu)++imu_errors;
        }
        now=millis();uint32_t due=(now-last)/PERIOD_MS;
        if(!due)continue;
        last+=due*PERIOD_MS;seq+=due;
        uint16_t counter=wheel_count();int32_t delta=wheel_delta(prev,counter,ENC_AB!=0);prev=counter;
        /* saturate to avoid signed overflow in unusually long runs */
        if(delta>0 && count>INT32_MAX-delta)count=INT32_MAX;
        else if(delta<0 && count<INT32_MIN-delta)count=INT32_MIN;
        else count+=delta;
        Sample s={.seq=seq,.t_ms=now,.enc_count=count,.gps_rx_err=gps_faults()};
        if(imu && now-woke>=100u){
            s.imu_ok=imu_z(addr,&s.gz_raw);
            if(!s.imu_ok){++imu_errors;imu=false;tried=millis();}
        }
        s.imu_err=imu_errors;
        char line[160];if(bench_csv(line,sizeof line,&s,&gps))log_line(line);
    }
}
