#include "wheel_rx.h"
#include <limits.h>
bool wheel_stale(const WheelRx *s,uint32_t now){return !s->active||now-s->last_ms>=WHEEL_TIMEOUT_MS;}
RxResult wheel_ingest(WheelRx *s,const Wheel *w,uint32_t now){
 const bool reset=(w->flags&W_RESYNC)!=0;
 if(!(w->flags&W_VALID)){s->active=false;s->speed=0;s->reset_high=false;return RX_INVALID;}
 const uint8_t dseq=(uint8_t)(w->seq-s->seq);
 bool base=wheel_stale(s,now)||(reset&&!s->reset_high);
 if(!base&&(dseq==0||dseq>=128u)){s->ignored++;return RX_IGNORED;}
 const uint32_t raw=(uint32_t)w->count, ud=raw-s->raw;
 const int64_t delta=ud<=INT32_MAX?(int64_t)ud:(int64_t)ud-INT64_C(4294967296);
 /* Reject backward counts on a one-channel source; protect against unmarked reboot jumps. */
 if(!base&&((!(w->flags&W_DIRECTION)&&delta<0)||delta>8192||delta< -8192))base=true;
 if(!base){
   int64_t next=(int64_t)s->total+delta;
   s->total=next>INT32_MAX?INT32_MAX:next<INT32_MIN?INT32_MIN:(int32_t)next;
   s->missing+=(uint32_t)(dseq-1u);
 }else{s->rebase++;}
 s->active=true;s->raw=raw;s->seq=w->seq;s->last_ms=now;s->reset_high=reset;
 s->speed=base?0:w->speed;
 return base?RX_BASELINE:RX_DELTA;
}
