// CE437 M3 speed ECU: Arduino-ESP32 3.3.11, classic ESP32 DevKit, 115200.
// NoHall (default): PWM jumper GPIO27 -> GPIO32; power off before rewiring.
#ifndef INPUT_MODE_HALL
#define INPUT_MODE_HALL 0
#endif
#ifndef MM_PER_COUNT
#define MM_PER_COUNT 25.0f   // assumed demo scale, not a physical calibration
#endif
#ifndef PWM_TEST_HZ
#define PWM_TEST_HZ 20
#endif
// No ESP32 OLED in the NoHall build.
#ifndef ENABLE_OLED
#define ENABLE_OLED 0
#endif
// Wi-Fi credentials are placeholders; never commit real ones.
#ifndef WEB_ENABLE
#define WEB_ENABLE 1
#endif
#ifndef WEB_PUBLISH_MS
#define WEB_PUBLISH_MS 500
#endif
#ifndef WEB_WIFI_SSID
#define WEB_WIFI_SSID "YOUR_WIFI_SSID"
#endif
#ifndef WEB_WIFI_PASSWORD
#define WEB_WIFI_PASSWORD "YOUR_WIFI_PASSWORD"
#endif
#include "speed_node.h"

void setup() { speed_node::begin(); }
void loop() { speed_node::poll(); }
