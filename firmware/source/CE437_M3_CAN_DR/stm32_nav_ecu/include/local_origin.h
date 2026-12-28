#ifndef M3_LOCAL_ORIGIN_H
#define M3_LOCAL_ORIGIN_H
#include "dr2d.h"
/* Seed tương đối khi bật --local-origin: không có gốc địa lý, không dùng GPS. */
static inline bool seed_local_origin(DrState *s,const DrInput *in,bool wheel_ok) {
    if(s->positioned || !s->have_input || !wheel_ok || !in->imu_ok || !s->prev.imu_ok)return false;
    s->positioned=s->chain_ok=s->heading_ok=true;
    s->mode=DR_OUTAGE;s->outage_start=s->anchor_tick=in->t_ms;
    s->x=s->y=s->uncertainty=0;
    s->prev.enc_count=in->enc_count; /* lấy mốc vị trí 0 ngay tại đây *lúc này* */
    return true;
}
#endif
