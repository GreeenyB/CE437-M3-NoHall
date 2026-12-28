// Test trên host. Chỉ in các dòng JSON đã serialize; kiểm ngữ nghĩa chi tiết ở test_web_payload.py.
#include "../esp32_speed_ecu/telemetry_web_payload.h"
#include <assert.h>
#include <limits.h>
#include <string.h>
using namespace ce437_web;
static void out(const TelemetrySnapshot& s, uint32_t now) {
  char data[PAYLOAD_CAP];
  const size_t n = formatPayload(data, sizeof data, s, now);
  assert(n && n == strlen(data));
  puts(data);
}
int main() {
  TelemetrySnapshot p = {};
  p.t_ms=123456; p.xy_received_ms=123456; p.nav_received_ms=123456;
  p.count=200; p.speed_mm_s=250; p.x_mm=5000; p.y_mm=120; p.yaw_mrad=20;
  p.seq=42; p.nav_mode=2; p.nav_flags=7; p.gps_age_100ms=4;
  p.running=p.have_xy=p.have_nav=p.wheel_valid=true;
  out(p,123456);                 // 0: ví dụ hợp lệ khớp schema
  out(p,123656);                 // 1: đúng 200 ms -> stale
  p.xy_received_ms=123256;
  out(p,123456);                 // 2: XY stale riêng, nav vẫn còn mới
  p.xy_received_ms=123456;
  p.nav_mode=0;p.nav_flags=7;    // 3: WAIT_FIX, không bao giờ coi 0/0 mặc định là vị trí hợp lệ
  out(p,123456);
  p.nav_mode=255;               // 4: mode không hợp lệ
  out(p,123456);
  p.nav_mode=3;p.nav_flags=1;p.gps_age_100ms=255;p.wheel_valid=false;
  out(p,123456);                // 5: recovery, heading/wheel/tuổi GPS không có
  p.wheel_valid=true;p.hall=true;p.nav_flags=255;p.gps_age_100ms=254;
  p.t_ms=UINT32_MAX;p.x_mm=INT32_MIN;p.y_mm=INT32_MAX;p.count=INT32_MIN;
  p.yaw_mrad=INT16_MIN;p.speed_mm_s=INT16_MAX;p.seq=255;
  p.xy_received_ms=UINT32_MAX-20;p.nav_received_ms=UINT32_MAX-20;
  out(p,29);                    // 6: giá trị nguyên cực trị và millis uint32 tràn
  p.running=false;
  out(p,29);                    // 7: CAN bus dừng
  char small[8]={'!','\0'};
  assert(!formatPayload(small,sizeof small,p,29) && !small[0]);
  assert(!formatPayload(nullptr,0,p,29));
}
