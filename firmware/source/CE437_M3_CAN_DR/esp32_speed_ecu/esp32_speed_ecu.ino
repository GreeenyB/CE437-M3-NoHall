// CE437 M3: ECU tốc độ, Arduino-ESP32 3.3.11, ESP32 DevKit classic, Serial 115200.
// NoHall (mặc định): jumper PWM GPIO27 -> GPIO32; tắt nguồn trước khi đổi dây.
#ifndef INPUT_MODE_HALL
#define INPUT_MODE_HALL 0
#endif
#ifndef MM_PER_COUNT
#define MM_PER_COUNT 25.0f   // hệ số giả định của demo, không phải hiệu chuẩn thực tế
#endif
#ifndef PWM_TEST_HZ
#define PWM_TEST_HZ 20
#endif
// Bản NoHall không dùng OLED trên ESP32.
#ifndef ENABLE_OLED
#define ENABLE_OLED 0
#endif
// Tài khoản Wi-Fi để placeholder; không commit thông tin thật.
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
