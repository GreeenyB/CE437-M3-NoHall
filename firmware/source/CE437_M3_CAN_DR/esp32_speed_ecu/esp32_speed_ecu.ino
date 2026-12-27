// CE437 M3: Arduino-ESP32 3.3.11, classic ESP32 Dev Module, USB/UART0 115200.
// NoHall release default: A (PWM), no external Hall or magnets.
// A: INPUT_MODE_HALL=0; jumper GPIO27 -> GPIO32, no Hall OUT connected.
// Power OFF before moving wires. GPIO27 is never driven in mode B.
#ifndef INPUT_MODE_HALL
#define INPUT_MODE_HALL 0
#endif
#ifndef MM_PER_COUNT
#define MM_PER_COUNT 25.0f   // assumed demo scale, not a physical calibration
#endif
#ifndef PWM_TEST_HZ
#define PWM_TEST_HZ 20
#endif
// NoHall: no ESP32 OLED. The STM32 v2 drives its ILI9341 shield independently.
#ifndef ENABLE_OLED
#define ENABLE_OLED 0
#endif
// Public web telemetry. Change these private hotspot values only for your own kit.
// Never commit a sketch containing a real Wi-Fi password to a public repository.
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
