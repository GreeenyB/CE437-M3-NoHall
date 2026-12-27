#pragma once
// ESP32 Wi-Fi/MQTT is a separate low-priority task. Only fixed-size snapshots
// and status enum cross queues. No network API is called in the 20 Hz loop.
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

// Only called by Arduino loop task; never print from the Wi-Fi worker.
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
  mqtt.setSocketTimeout(3); // MQTT CONNACK / read wait, in seconds
  // Fixed 512B budget: 400B JSON + topic + packet header fit.
  if (!mqtt.setBufferSize(512)) { postState(State::Disabled); vTaskDelete(nullptr); return; }
  socket.setConnectionTimeout(3000); // TCP connect; DNS may take longer
  // Blocking DNS, TCP and CONNACK waits are isolated in this worker.
  char clientId[40];
  const uint64_t chip=ESP.getEfuseMac();
  snprintf(clientId,sizeof clientId,"ce437-23521100-%012" PRIx64,chip&UINT64_C(0xffffffffffff));
  WiFi.persistent(false);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(false); // own attempt schedule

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
      lastPublish=now; // Never replay missed time slots.
      TelemetrySnapshot s{};
      const bool haveSample=xQueuePeek(sampleQueue,&s,0)==pdTRUE;
      const uint32_t sampleNow=millis();
      if (haveSample && uint32_t(sampleNow-s.t_ms)<MAX_SAMPLE_AGE_MS) {
        char body[PAYLOAD_CAP];
        const size_t n=formatPayload(body,sizeof body,s,sampleNow);
        // PubSubClient publish() is QoS 0. False retained argument is explicit.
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
  // Classic ESP32 loop task normally on core 1; network worker core 0, priority 1.
  // 8192-byte stack leaves room for TLS-free TCP/MQTT, Wi-Fi and JSON formatting.
  if (xTaskCreatePinnedToCore(networkWorker,"ce437_web",8192,nullptr,1,&workerHandle,0)!=pdPASS) {
    vQueueDelete(sampleQueue); sampleQueue=nullptr;
    postState(State::Disabled);
  }
}
} // namespace ce437_web
#endif // WEB_ENABLE
