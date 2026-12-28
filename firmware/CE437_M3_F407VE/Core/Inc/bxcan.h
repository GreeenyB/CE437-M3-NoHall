#ifndef BXCAN_H
#define BXCAN_H
#include "can_protocol.h"
typedef struct {uint32_t rx, bad_rx, fifo_overrun, tx_pair, tx_skip, tx_ok, tx_fail, boff_seen;} CanStats;
bool can_begin(void);
bool can_wheel(Wheel *w);
bool can_nav_pair(const Position *p,const Nav *n);
bool can_service(void);  /* trả về bus-off hiện tại; đồng thời thu kết quả mailbox và FOVR */
extern CanStats cs;
#endif
