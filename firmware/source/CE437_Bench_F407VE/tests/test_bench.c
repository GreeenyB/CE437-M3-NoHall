#include "bench.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
static unsigned checks;
#define T(x) do { ++checks;if(!(x)){fprintf(stderr,"FAIL line %d: %s\n",__LINE__,#x);exit(1);} }while(0)
static void send(Gps *g,const char *s,uint32_t t){while(*s)gps_feed(g,(uint8_t)*s++,t);}
static void body(Gps *g,const char *s,uint32_t t){
    unsigned sum=0;for(const char*p=s;*p;p++)sum^=(uint8_t)*p;
    char line[190];snprintf(line,sizeof line,"$%s*%02X\r\n",s,sum);send(g,line,t);
}
int main(void){
    Gps g={0}; char row[160]; Sample s={.seq=1,.t_ms=50};
    T(!gps_fresh(&g,0));T(bench_csv(row,sizeof row,&s,&g)>0);
    T(strcmp(row,"1,50,0,0,,,0,,,,0,0,0,0,0,0")==0);
    const char *good="GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W";
    send(&g,"$GPRMC,123519,A,4807.038,N,01131.000,E,022.4,084.4,230394,003.1,W*6A\r\n",100);
    T(g.ever && g.active && g.bad==0);T(g.lat_e7==481173000 && g.lon_e7==115166667);
    T(gps_fresh(&g,2600));T(!gps_fresh(&g,2601));
    send(&g,"$GPRMC,something*00\n",120);T(g.bad==1 && g.last_fix_ms==100);
    body(&g,"GPRMC,123520,V,,,,,,,",140);T(!gps_fresh(&g,141) && g.last_fix_ms==100);
    body(&g,"GNRMC,123520,A,3456.0000,S,12330.0000,W,",200);T(gps_fresh(&g,200));
    T(g.lat_e7==-349333333 && g.lon_e7==-1235000000);
    body(&g,"GPRMC,1,A,9060.0,N,18100.0,E,",220);T(g.bad==2 && g.last_fix_ms==200);
    body(&g,"GPRMC,1,A,9000.00000001,N,18000.0,E,",221);T(g.bad==3 && g.last_fix_ms==200);
    body(&g,"GPGGA,1,2,3",222);T(g.bad==3 && g.last_fix_ms==200);
    send(&g,"$broken$GPRMC,1,A*FF\n",223);T(g.bad==4);
    gps_feed(&g,'$',224);for(unsigned i=0;i<160;i++)gps_feed(&g,'x',224);gps_feed(&g,'\n',224);T(g.bad==5);
    body(&g,good,UINT32_MAX-20);T(gps_fresh(&g,12));T(!gps_fresh(&g,2480));
    s.t_ms=10;s.imu_ok=true;s.gz_raw=-131;s.enc_count=INT32_MIN;
    T(bench_csv(row,sizeof row,&s,&g)>0);
    char expected[160];snprintf(expected,sizeof expected,"1,10,-2147483648,1,-131,-1000,1,31,481173000,115166667,0,5,0,0,%lu,6",(unsigned long)g.bytes);
    T(strcmp(row,expected)==0);T(g.bytes>0 && g.rmc==6);
    T(bench_csv(row,5,&s,&g)==0 && row[0]==0);
    T(wheel_delta(65530,3,true)==9);T(wheel_delta(3,65530,true)==-9);
    T(wheel_delta(65535,0,false)==1);T(wheel_delta(1,0,false)==65535);
    T(gyro_mdps(131)==1000);T(gyro_mdps(-131)==-1000);T(gyro_mdps(0)==0);
    T(gyro_mdps(INT16_MIN)==-250137);
    printf("PASS: %u C checks\n",checks);return 0;
}
