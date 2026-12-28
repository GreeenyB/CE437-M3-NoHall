#ifndef CE437_CAN_PROTOCOL_H
#define CE437_CAN_PROTOCOL_H
#include <stdint.h>
#include <stdbool.h>
#define ID_WHEEL 0x100u
#define ID_POSITION 0x200u
#define ID_NAV 0x201u
#define W_VALID 1u
#define W_DIRECTION 2u
#define W_RESYNC 4u
typedef struct { int32_t count; int16_t speed; uint8_t seq, flags; } Wheel; /* count: xung tích luỹ; speed: mm/s; cờ W_* */
typedef struct { int32_t x, y; } Position; /* toạ độ cục bộ, đơn vị mm */
typedef struct { int16_t yaw, speed; uint8_t mode, flags, seq, age; } Nav; /* yaw: mrad; speed: mm/s; age: 100 ms */
#ifdef __cplusplus
extern "C" {
#endif
void wheel_encode(uint8_t d[8],const Wheel *w);
void position_encode(uint8_t d[8],const Position *p);
void nav_encode(uint8_t d[8],const Nav *n);
/* Tầng điều khiển CAN phải tự loại IDE/RTR; các hàm này chỉ kiểm ID + DLC. */
bool wheel_decode(uint32_t id,unsigned dlc,const uint8_t *d,Wheel *w);
bool position_decode(uint32_t id,unsigned dlc,const uint8_t *d,Position *p);
bool nav_decode(uint32_t id,unsigned dlc,const uint8_t *d,Nav *n);
#ifdef __cplusplus
}
#endif
#endif
