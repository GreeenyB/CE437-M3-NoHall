#pragma once
// Wi-Fi/MQTT chạy trong task ưu tiên thấp; chỉ snapshot + trạng thái đi qua queue.
#if WEB_ENABLE != 0 && WEB_ENABLE != 1
#error "WEB_ENABLE must be 0 or 1"
#endif

#if WEB_ENABLE
#include <Arduino.h>
#include <WiFi.h>
#include <PubSubClient.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <inttypes.h>
#include "telemetry_web_payload.h"

namespace ce437_web {
static_assert(WEB_PUBLISH_MS >= 200 && WEB_PUBLISH_MS <= 60000,
              "WEB_PUBLISH_MS must be 200..60000 milliseconds");
constexpr char BROKER[] = "broker.hivemq.com";
constexpr uint16_t PORT = 1883;
constexpr char TOPIC[] = "greenyb/ce437/23521100/telemetry";
constexpr uint32_t MAX_SAMPLE_AGE_MS = 200;
constexpr uint32_t INITIAL_BACKOFF_MS = 2000;
constexpr uint32_t MAX_BACKOFF_MS = 30000;
constexpr uint32_t WIFI_ATTEMPT_MS = 10000;

enum class State: uint8_t { Boot, WiFiConnecting, WiFiOffline, MqttConnecting,
                            MqttOffline, Online, Disabled };
QueueHandle_t sampleQueue = nullptr, statusQueue = nullptr;
TaskHandle_t workerHandle = nullptr;
State lastMainState=State::Boot;

// Chỉ task loop của Arduino gọi; task Wi-Fi không bao giờ in Serial.
const char* statusLine(State s) {
  switch (s) {
    case State::WiFiConnecting: return "#WEB WiFi connecting\n";
    case State::WiFiOffline: return "#WEB WiFi offline; retry later\n";
    case State::MqttConnecting: return "#WEB WiFi OK; MQTT connecting\n";
    case State::MqttOffline: return "#WEB MQTT offline; retry later\n";
    case State::Online: return "#WEB MQTT connected; publish enabled\n";
    case State::Disabled: return "#WEB disabled (resource/init failure)\n";
    default: return "#WEB initializing\n";
  }
}
void reportStatus() {
  State s;
  if (!statusQueue || xQueuePeek(statusQueue,&s,0)!=pdTRUE || s==lastMainState) return;
  const char* line=statusLine(s);
  const size_t n=strlen(line);
  if (Serial.availableForWrite()>=int(n)) {
    Serial.write(reinterpret_cast<const uint8_t*>(line),n);
    lastMainState=s;
  }
}

void submit(const TelemetrySnapshot& s) {
  if (sampleQueue) (void)xQueueOverwrite(sampleQueue,&s);
}
void postState(State s) {
  if (statusQueue) (void)xQueueOverwrite(statusQueue,&s);
}
uint32_t growBackoff(uint32_t n) {
  return n>=MAX_BACKOFF_MS/2 ? MAX_BACKOFF_MS : n*2;
}
bool due(uint32_t now,uint32_t deadline) {
  return int32_t(now-deadline)>=0;
}

void networkWorker(void*) {
  WiFiClient socket;
  PubSubClient mqtt(socket);
  mqtt.setServer(BROKER,PORT);
  mqtt.setKeepAlive(15);
  mqtt.setSocketTimeout(3); // Thời gian chờ CONNACK/đọc MQTT, tính bằng giây
  // Buffer 512 B đủ cho JSON 400 B + topic + header.
  if (!mqtt.setBufferSize(512)) { postState(State::Disabled); vTaskDelete(nullptr); return; }
  socket.setConnectionTimeout(3000); // Timeout nối TCP; phân giải DNS có thể lâu hơn
  // DNS/TCP/CONNACK chặn vẫn nằm trong task này.
  char clientId[40];
  const uint64_t chip=ESP.getEfuseMac();
  snprintf(clientId,sizeof clientId,"ce437-23521100-%012" PRIx64,chip&UINT64_C(0xffffffffffff));
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false); // tự lên lịch thử lại

  uint32_t now=millis(), nextWiFi=now, nextMQTT=now;
  uint32_t wifiDelay=INITIAL_BACKOFF_MS, mqttDelay=INITIAL_BACKOFF_MS;
  uint32_t wifiStart=now, lastPublish=now;
  bool wifiPending=false, wasWiFi=false, online=false;
  for (;;) {
    now=millis();
    if (WiFi.status()!=WL_CONNECTED) {
      if (wasWiFi) {
        wasWiFi=false; online=false; socket.stop();
        wifiPending=false; nextWiFi=now; wifiDelay=INITIAL_BACKOFF_MS;
        postState(State::WiFiOffline);
      }
      if (wifiPending && uint32_t(now-wifiStart)>=WIFI_ATTEMPT_MS) {
        WiFi.disconnect(false,false);
        wifiPending=false; nextWiFi=millis()+wifiDelay; wifiDelay=growBackoff(wifiDelay);
        postState(State::WiFiOffline);
      }
      if (!wifiPending && due(millis(),nextWiFi)) {
        postState(State::WiFiConnecting);
        WiFi.begin(WEB_WIFI_SSID,WEB_WIFI_PASSWORD);
        wifiStart=millis(); wifiPending=true;
      }
      vTaskDelay(pdMS_TO_TICKS(50)); continue;
    }

    if (!wasWiFi) {
      wasWiFi=true; wifiPending=false; wifiDelay=INITIAL_BACKOFF_MS;
      nextMQTT=millis(); mqttDelay=INITIAL_BACKOFF_MS;
    }

    if (!mqtt.connected()) {
      if (online) {
        online=false; nextMQTT=millis()+INITIAL_BACKOFF_MS;
        postState(State::MqttOffline);
      }
      if (!due(millis(),nextMQTT)) { vTaskDelay(pdMS_TO_TICKS(50)); continue; }
      postState(State::MqttConnecting);
      if (!mqtt.connect(clientId)) {
        socket.stop();
        nextMQTT=millis()+mqttDelay; mqttDelay=growBackoff(mqttDelay);
        postState(State::MqttOffline);
        vTaskDelay(pdMS_TO_TICKS(50)); continue;
      }
      online=true; mqttDelay=INITIAL_BACKOFF_MS; lastPublish=millis()-WEB_PUBLISH_MS;
      postState(State::Online);
    }

    if (!mqtt.loop()) {
      socket.stop(); online=false; nextMQTT=millis()+INITIAL_BACKOFF_MS;
      postState(State::MqttOffline);
      vTaskDelay(pdMS_TO_TICKS(50)); continue;
    }
    now=millis();
    if (uint32_t(now-lastPublish)>=WEB_PUBLISH_MS) {
      lastPublish=now; // Không phát bù các mốc thời gian đã lỡ.
      TelemetrySnapshot s{};
      const bool haveSample=xQueuePeek(sampleQueue,&s,0)==pdTRUE;
      const uint32_t sampleNow=millis();
      if (haveSample && uint32_t(sampleNow-s.t_ms)<MAX_SAMPLE_AGE_MS) {
        char body[PAYLOAD_CAP];
        const size_t n=formatPayload(body,sizeof body,s,sampleNow);
        // publish() của PubSubClient là QoS 0; tham số retained=false ghi rõ.
        if (n && !mqtt.publish(TOPIC,reinterpret_cast<const uint8_t*>(body),unsigned(n),false)) {
          socket.stop(); online=false; nextMQTT=millis()+INITIAL_BACKOFF_MS;
          postState(State::MqttOffline);
        }
      }
    }
    vTaskDelay(pdMS_TO_TICKS(25));
  }
}

void start() {
  statusQueue=xQueueCreate(1,sizeof(State));
  sampleQueue=xQueueCreate(1,sizeof(TelemetrySnapshot));
  if (!statusQueue || !sampleQueue) {
    if (sampleQueue) { vQueueDelete(sampleQueue); sampleQueue=nullptr; }
    if (statusQueue) { vQueueDelete(statusQueue); statusQueue=nullptr; }
    const char* line=statusLine(State::Disabled);
    if (Serial.availableForWrite()>=int(strlen(line))) Serial.print(line);
    return;
  }
  postState(State::Boot);
  // Task mạng ghim core 0, ưu tiên 1, stack 8192 B (task loop ở core 1).
  if (xTaskCreatePinnedToCore(networkWorker,"ce437_web",8192,nullptr,1,&workerHandle,0)!=pdPASS) {
    vQueueDelete(sampleQueue); sampleQueue=nullptr;
    postState(State::Disabled);
  }
}
} // hết namespace ce437_web
#endif // hết #if WEB_ENABLE
