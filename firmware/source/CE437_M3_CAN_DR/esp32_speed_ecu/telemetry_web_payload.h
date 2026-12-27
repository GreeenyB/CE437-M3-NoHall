#pragma once
// Portable C++11 snapshot/formatter for the CE437 M3 read-only web telemetry.
// The 0x200 and 0x201 frames are independently timestamped, not an atomic pair.
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <inttypes.h>
#include <type_traits>

namespace ce437_web {
constexpr size_t PAYLOAD_CAP = 400;
constexpr uint32_t FRAME_EXPIRY_MS = 200;
struct TelemetrySnapshot {
  uint32_t t_ms, xy_received_ms, nav_received_ms;
  int32_t count, x_mm, y_mm;
  int16_t speed_mm_s, yaw_mrad;
  uint8_t seq, nav_mode, nav_flags, gps_age_100ms;
  bool hall, running, have_xy, have_nav, wheel_valid;
};
static_assert(std::is_trivially_copyable<TelemetrySnapshot>::value,
              "Snapshot must be safe to copy through a FreeRTOS queue");

inline const char* tf(bool b) { return b ? "true" : "false"; }
inline const char* modeName(uint8_t mode) {
  switch (mode) {
    case 0: return "\"WAIT_FIX\"";
    case 1: return "\"GPS_TRACK\"";
    case 2: return "\"OUTAGE\"";
    case 3: return "\"RECOVERY\"";
    default: return "null";
  }
}
inline const char* signedOrNull(char (&buf)[16], bool valid, int32_t value) {
  if (!valid) return "null";
  snprintf(buf, sizeof buf, "%" PRId32, value);
  return buf;
}
// Return payload byte length without terminating NUL, or 0 if unusable.
// now_ms is read in the publisher (after queue wait), using the same uint32 clock.
// Worker must discard snapshots that are already stale before publishing.
inline size_t formatPayload(char* dst, size_t cap, const TelemetrySnapshot& s, uint32_t now_ms) {
  if (!dst || !cap) return 0;
  dst[0] = '\0';
  const uint32_t xy_age = now_ms - s.xy_received_ms;
  const uint32_t nav_age = now_ms - s.nav_received_ms;
  const bool xy_fresh = s.running && s.have_xy && xy_age < FRAME_EXPIRY_MS;
  const bool nav_fresh = s.running && s.have_nav && nav_age < FRAME_EXPIRY_MS;
  const bool mode_known = nav_fresh && s.nav_mode <= 3u;
  const bool can_ok = xy_fresh && nav_fresh;
  const bool positioned = can_ok && mode_known && s.nav_mode != 0u && (s.nav_flags & 1u);
  const bool heading = mode_known && (s.nav_flags & 2u);
  const bool gps_fix = nav_fresh && (s.nav_flags & 4u);
  // 255 is the protocol saturation/unknown sentinel; otherwise age is
  // quantized by sender in 100ms units (use the exact field conversion).
  const bool gps_age_known = nav_fresh && s.gps_age_100ms < 255u;
  const int32_t gps_age_ms = int32_t(s.gps_age_100ms) * 100;
  char x[16], y[16], yaw[16], speed[16], count[16], flags[16], age[16];
  const int n = snprintf(dst, cap,
    "{\"schema\":\"ce437.m3.v1\",\"src\":\"esp32\",\"branch\":\"%s\","
    "\"t_ms\":%" PRIu32 ",\"seq\":%u,\"mode\":%s,"
    "\"x_mm\":%s,\"y_mm\":%s,\"yaw_mrad\":%s,\"speed_mm_s\":%s,\"enc_count\":%s,"
    "\"gps_fix\":%s,\"gps_age_ms\":%s,\"can_ok\":%s,\"wheel_valid\":%s,"
    "\"unc_cm\":null,\"flags\":%s}",
    s.hall ? "Hall" : "noHall", s.t_ms, unsigned(s.seq),
    mode_known ? modeName(s.nav_mode) : "null",
    signedOrNull(x, positioned, s.x_mm), signedOrNull(y, positioned, s.y_mm),
    signedOrNull(yaw, heading, s.yaw_mrad),
    signedOrNull(speed, s.wheel_valid, s.speed_mm_s), signedOrNull(count, s.wheel_valid, s.count),
    tf(gps_fix), signedOrNull(age, gps_age_known, gps_age_ms), tf(can_ok), tf(s.wheel_valid),
    signedOrNull(flags, nav_fresh, s.nav_flags));
  if (n <= 0 || size_t(n) >= cap) { dst[0] = '\0'; return 0; }
  return size_t(n);
}
} // namespace ce437_web
