#include "can_protocol.h"
#include <limits.h>
static void put(uint8_t *d,uint32_t v,unsigned n){
 for(unsigned i=0;i<n;i++){d[i]=(uint8_t)v;v>>=8;}
}
static uint32_t get(const uint8_t *d,unsigned n){
 uint32_t v=0;for(unsigned i=0;i<n;i++)v|=(uint32_t)d[i]<<(8*i);return v;
}
static int32_t s32(uint32_t v){return v<=INT32_MAX?(int32_t)v:-1-(int32_t)(UINT32_MAX-v);}
static int16_t s16(uint32_t v){return (int16_t)(v<=INT16_MAX?(int32_t)v:(int32_t)v-65536);}
void wheel_encode(uint8_t d[8],const Wheel *w){
 put(d,(uint32_t)w->count,4);put(d+4,(uint16_t)w->speed,2);d[6]=w->seq;d[7]=w->flags;
}
void position_encode(uint8_t d[8],const Position *p){put(d,(uint32_t)p->x,4);put(d+4,(uint32_t)p->y,4);}
void nav_encode(uint8_t d[8],const Nav *n){
 put(d,(uint16_t)n->yaw,2);put(d+2,(uint16_t)n->speed,2);d[4]=n->mode;d[5]=n->flags;d[6]=n->seq;d[7]=n->age;
}
bool wheel_decode(uint32_t id,unsigned dlc,const uint8_t *d,Wheel *w){
 if(id!=ID_WHEEL||dlc!=8||!d||!w)return false;
 *w=(Wheel){s32(get(d,4)),s16(get(d+4,2)),d[6],d[7]};return true;
}
bool position_decode(uint32_t id,unsigned dlc,const uint8_t *d,Position *p){
 if(id!=ID_POSITION||dlc!=8||!d||!p)return false;
 *p=(Position){s32(get(d,4)),s32(get(d+4,4))};return true;
}
bool nav_decode(uint32_t id,unsigned dlc,const uint8_t *d,Nav *n){
 if(id!=ID_NAV||dlc!=8||!d||!n)return false;
 *n=(Nav){s16(get(d,2)),s16(get(d+2,2)),d[4],d[5],d[6],d[7]};return true;
}
