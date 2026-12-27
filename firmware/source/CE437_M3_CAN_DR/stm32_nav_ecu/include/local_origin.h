#ifndef M3_LOCAL_ORIGIN_H
#define M3_LOCAL_ORIGIN_H
#include "dr2d.h"
/* Separate opt-in relative bench run. Do not later apply an absolute GPS fix;
   this run has NO geodetic origin. No fabricated DrInput is created. */
static inline bool seed_local_origin(DrState *s,const DrInput *in,bool wheel_ok) {
    if(s->positioned || !s->have_input || !wheel_ok || !in->imu_ok || !s->prev.imu_ok)return false;
    s->positioned=s->chain_ok=s->heading_ok=true;
    s->mode=DR_OUTAGE;s->outage_start=s->anchor_tick=in->t_ms;
    s->x=s->y=s->uncertainty=0;
    s->prev.enc_count=in->enc_count; /* take position zero *now* */
    return true;
}
#endif
