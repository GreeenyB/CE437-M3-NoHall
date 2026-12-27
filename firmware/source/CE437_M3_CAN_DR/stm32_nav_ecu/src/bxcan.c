/* STM32F407, RM0090 bxCAN (CAN1). Normal mode unless bench loopback explicitly selected.
   Register offsets are from CAN1 (0x40006400); all waits at init are bounded. */
#include "bxcan.h"
#include "hw.h"
#define R(a) (*(volatile uint32_t *)(uintptr_t)(a))
#define B(n) (UINT32_C(1)<<(n))
#define RCC 0x40023800u
#define GPB 0x40020400u
#define CAN 0x40006400u
#define C(n) R(CAN+(n))
#define MCR C(0)
#define MSR C(4)
#define TSR C(8)
#define RF0R C(0x0c)
#define ESR C(0x18)
#define BTR C(0x1c)
#ifndef CAN_LOOPBACK
#define CAN_LOOPBACK 0
#endif
CanStats cs;
static bool prev_boff;
static void send(unsigned mb,uint32_t id,const uint8_t *d);
static bool wait_inak(bool want){
 uint32_t t=millis();
 do{if(((MSR&1u)!=0)==want)return true;}while(millis()-t<30);
 return false;
}
bool can_begin(void){
 R(RCC+0x30)|=B(1);R(RCC+0x40)|=B(25);(void)R(RCC+0x40);
 R(RCC+0x20)|=B(25);R(RCC+0x20)&=~B(25);
 R(GPB+0x24)=(R(GPB+0x24)&~255u)|0x99u;
 R(GPB+4)&=~(B(8)|B(9));
 R(GPB+8)=(R(GPB+8)&~(15u<<16))|(5u<<16);
 R(GPB+0xc)=(R(GPB+0xc)&~(15u<<16))|(1u<<16);
 R(GPB)=(R(GPB)&~(15u<<16))|(10u<<16);
 /* Clear SLEEP, request initialization. TXFP = order of request, NART = single-shot,
    ABOM = automatic protocol recovery after 128 occurrences of 11 recessive bits. */
 MCR=B(0)|B(2)|B(4)|B(6);
 if(!wait_inak(true))return false;
 BTR=(CAN_LOOPBACK?(B(30)|B(31)):0u)|(1u<<20)|(12u<<16)|3u; /* SJW=1, BS2=2, BS1=13, prescaler=4 */
 C(0x200)|=1u; /* FINIT; retain reset CAN2SB */
 C(0x21c)&=~1u;C(0x204)&=~1u;C(0x20c)|=1u;C(0x214)&=~1u;
 C(0x240)=ID_WHEEL<<21;C(0x244)=(0x7ffu<<21)|B(2)|B(1); /* exact std data id, exclude RTR & IDE */
 C(0x21c)|=1u;C(0x200)&=~1u;
 MCR&=~1u;prev_boff=false;
 if(!wait_inak(false))return false;
#if CAN_LOOPBACK
 /* Real peripheral internal smoke only. Do not pass synthetic ticks on to DR. */
 Wheel tx={123,-45,7,W_VALID},rx={0};uint8_t d[8];wheel_encode(d,&tx);send(0,ID_WHEEL,d);
 uint32_t start=millis();
 do{if(can_wheel(&rx)){
    bool ok=rx.count==tx.count&&rx.speed==tx.speed&&rx.seq==tx.seq&&rx.flags==tx.flags;
    log_line(ok?"#LOOPBACK,INTERNAL_PASS":"#LOOPBACK,INTERNAL_FAIL");return ok;
 }}while(millis()-start<50u);
 log_line("#LOOPBACK,INTERNAL_TIMEOUT");return false;
#else
 return true;
#endif
}
bool can_service(void){
 uint32_t s=TSR;
 for(unsigned k=0;k<3;k++){
  unsigned q=8*k;if(s&B(q)){if(s&B(q+1))cs.tx_ok++;else cs.tx_fail++;TSR=B(q);}
 }
 if(RF0R&B(4)){cs.fifo_overrun++;RF0R=B(4);}
 bool boff=(ESR&B(2))!=0;
 if(boff&&!prev_boff)cs.boff_seen++;
 prev_boff=boff;return boff;
}
static void unpack(uint32_t x,uint8_t *d){for(unsigned j=0;j<4;j++){d[j]=(uint8_t)x;x>>=8;}}
static uint32_t pack(const uint8_t *d){
 return d[0]|((uint32_t)d[1]<<8)|((uint32_t)d[2]<<16)|((uint32_t)d[3]<<24);
}
bool can_wheel(Wheel *w){
 while((RF0R&3u)!=0u){
  uint32_t ir=C(0x1b0),len=C(0x1b4)&15u;uint8_t d[8];
  unpack(C(0x1b8),d);unpack(C(0x1bc),d+4);RF0R=B(5);
  if(!(ir&6u)&&wheel_decode(ir>>21,len,d,w)){cs.rx++;return true;}
  cs.bad_rx++;
 }
 return false;
}
static void send(unsigned mb,uint32_t id,const uint8_t *d){
 unsigned o=0x180u+16*mb; C(o+4)=8;C(o+8)=pack(d);C(o+12)=pack(d+4);
 C(o)=(id<<21)|1u; /* TXRQ last */
}
bool can_nav_pair(const Position *p,const Nav *n){
 unsigned free=(TSR>>26)&7u;
 if((ESR&B(2))||!free||!(free&(free-1u))){cs.tx_skip++;return false;}
 unsigned a=0;while(!(free&(1u<<a)))a++;free&=~(1u<<a);
 unsigned b=0;while(!(free&(1u<<b)))b++;
 uint8_t d[8];position_encode(d,p);send(a,ID_POSITION,d);nav_encode(d,n);send(b,ID_NAV,d);
 cs.tx_pair++;return true; /* enqueued, NOT proof that peer received */
}
