#ifndef WHEEL_RX_H
#define WHEEL_RX_H
#include "can_protocol.h"
#define WHEEL_TIMEOUT_MS 200u
typedef enum { RX_IGNORED,RX_BASELINE,RX_DELTA,RX_INVALID } RxResult;
typedef struct {
 bool active, reset_high;
 uint8_t seq;
 uint32_t raw,last_ms,missing,rebase,ignored;
 int32_t total; /* local continuous count, not sender count. Saturation is flagged by M2. */
 int16_t speed;
} WheelRx;
bool wheel_stale(const WheelRx *s,uint32_t now);
RxResult wheel_ingest(WheelRx *s,const Wheel *w,uint32_t now);
#endif
