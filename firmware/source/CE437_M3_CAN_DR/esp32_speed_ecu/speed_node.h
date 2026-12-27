#pragma once
#include <Arduino.h>
#include <driver/pulse_cnt.h>
#include <driver/twai.h>
#include <stdint.h>
#include <inttypes.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include "web_telemetry.h"
#if ENABLE_OLED != 0 && ENABLE_OLED != 1
#error "ENABLE_OLED must be 0 or 1"
#endif
#if ENABLE_OLED
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#endif
#if !CONFIG_IDF_TARGET_ESP32
#error "CE437 pin map requires a classic ESP32 DevKit (not S3/C3)"
#endif
#if INPUT_MODE_HALL != 0 && INPUT_MODE_HALL != 1
#error "INPUT_MODE_HALL must be 0 or 1"
#endif

namespace speed_node {
constexpr gpio_num_t CAN_TX = GPIO_NUM_25, CAN_RX = GPIO_NUM_26;
constexpr int HALL_PIN = 32, TEST_PIN = 27;
constexpr uint32_t PERIOD = 50, NAV_EXPIRY = 200;
constexpr int PCNT_LIMIT = 30000;
constexpr uint32_t ALERTS = TWAI_ALERT_BUS_OFF | TWAI_ALERT_BUS_RECOVERED |
                            TWAI_ALERT_TX_SUCCESS | TWAI_ALERT_TX_FAILED |
                            TWAI_ALERT_RX_QUEUE_FULL;
static_assert(MM_PER_COUNT > 0, "MM_PER_COUNT must be positive");

pcnt_unit_handle_t unit = nullptr;
pcnt_channel_handle_t channel = nullptr;
bool sensorReady = false, driverReady = false, running = false, paused = false;
bool haveXY = false, haveStatus = false, baseline = true, resetPending = true;
bool inFlight = false, flightSync = false;
uint32_t syncGeneration = 0, flightGeneration = 0;
uint32_t xyTime, navTime, ticker, lastReadMs, lastRaw, lastRecoveryTry;
int32_t reportCount, x_mm, y_mm;
int16_t reportSpeed, yaw_mrad;
uint8_t navMode, navFlags, gpsAge, wheelSeq, navSeq;
uint32_t txGood, txSkipped, txFailed, rxXY, rxStatus, busOffs, serialDropped, rxOverflow;
uint32_t lastHeader;
// YYYY-m-d provenance belongs in capture filenames. MID STREAM: plain header repeats every 5s.
constexpr const char* HEADER = "t_ms,enc_count,speed_mm_s,x_mm,y_mm,yaw_mrad,mode,flags,gps_age_100ms,can_ok,seq,nav_seq,xy_age_ms,nav_age_ms,input_mode,tx_ok,tx_skip,rx_xy,rx_nav,bus_off,serial_drop,tx_fail,rx_overflow,wheel_valid";

uint16_t read16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
uint32_t read32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}
int32_t signed32(uint32_t u) { return (u <= INT32_MAX) ? int32_t(u) : (-1 - int32_t(UINT32_MAX-u)); }
int16_t signed16(uint16_t u) { return (u <= INT16_MAX) ? int16_t(u) : int16_t(-1 - int32_t(UINT16_MAX-u)); }
void put16(uint8_t* b, uint16_t u) { b[0]=uint8_t(u); b[1]=uint8_t(u >> 8); }
void put32(uint8_t* b, uint32_t u) { for (unsigned i=0;i<4;++i) { b[i]=uint8_t(u); u >>= 8; } }

bool startCounter() {
  pinMode(HALL_PIN, INPUT_PULLUP);                // external pull-up preferred
  pcnt_unit_config_t cfg = {};
  cfg.high_limit = PCNT_LIMIT; cfg.low_limit = -PCNT_LIMIT;
  cfg.flags.accum_count = 1;                     // compensate when HW limit clears 16-bit counter
  if (pcnt_new_unit(&cfg, &unit) != ESP_OK) return false;
  pcnt_chan_config_t cc = {};
  cc.edge_gpio_num = HALL_PIN; cc.level_gpio_num = -1;
  if (pcnt_new_channel(unit, &cc, &channel) != ESP_OK) return false;
  if (pcnt_channel_set_edge_action(channel, PCNT_CHANNEL_EDGE_ACTION_HOLD,
                                   PCNT_CHANNEL_EDGE_ACTION_INCREASE) != ESP_OK) return false;
  if (pcnt_channel_set_level_action(channel, PCNT_CHANNEL_LEVEL_ACTION_KEEP,
                                    PCNT_CHANNEL_LEVEL_ACTION_KEEP) != ESP_OK) return false;
  pcnt_glitch_filter_config_t filter = {};
  filter.max_glitch_ns = 1000;                   // ignore tiny glitches, NOT a push-button debounce
  if (pcnt_unit_set_glitch_filter(unit, &filter) != ESP_OK ||
      pcnt_unit_add_watch_point(unit, PCNT_LIMIT) != ESP_OK ||
      pcnt_unit_add_watch_point(unit, -PCNT_LIMIT) != ESP_OK ||
      pcnt_unit_enable(unit) != ESP_OK || pcnt_unit_clear_count(unit) != ESP_OK ||
      pcnt_unit_start(unit) != ESP_OK) return false;
#if !INPUT_MODE_HALL
  // 20 Hz at 14 bits is achievable from the classic ESP32 LEDC sources.
  if (!ledcAttach(TEST_PIN, PWM_TEST_HZ, 14) || !ledcWrite(TEST_PIN, 8192)) return false;
#endif
  return true;
}

void syncNeeded() { ++syncGeneration; resetPending=true; baseline=true; }
bool startCan() {
  twai_general_config_t g = TWAI_GENERAL_CONFIG_DEFAULT(CAN_TX, CAN_RX, TWAI_MODE_NORMAL);
  g.tx_queue_len=0; g.rx_queue_len=32; g.alerts_enabled=ALERTS;
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_250KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  if (twai_driver_install(&g, &timing, &filter)!=ESP_OK) return false;
  driverReady=true; return twai_start()==ESP_OK;
}

// Only one application TX is in flight. Single-shot means an old sample is not
// retransmitted indefinitely after an outage. Cumulative ticks cover an isolated miss.
// In this two-node bench a link-layer ACK can ONLY be from the F407; still not an app receipt.
void serviceCAN() {
  if (!driverReady) return;
  uint32_t a=0; (void)twai_read_alerts(&a, 0);
  if (a & TWAI_ALERT_TX_SUCCESS) {
    ++txGood;
    if (inFlight && flightSync && flightGeneration==syncGeneration) resetPending=false;
    inFlight=false;
  }
  if (a & TWAI_ALERT_TX_FAILED) { ++txFailed; inFlight=false; }
  if (a & TWAI_ALERT_RX_QUEUE_FULL) ++rxOverflow;  // event count; alerts may coalesce
  if (a & TWAI_ALERT_BUS_OFF) {
    ++busOffs; running=false; inFlight=false; haveXY=haveStatus=false; syncNeeded();
    (void)twai_initiate_recovery();
  }
  if (a & TWAI_ALERT_BUS_RECOVERED) {
    running=(twai_start()==ESP_OK); inFlight=false; syncNeeded();
  }
  uint32_t now=millis();
  if (!running && uint32_t(now-lastRecoveryTry)>=500) {
    lastRecoveryTry=now;
    twai_status_info_t s={};
    if (twai_get_status_info(&s)==ESP_OK) {
      if (s.state==TWAI_STATE_BUS_OFF) (void)twai_initiate_recovery();
      else if (s.state==TWAI_STATE_STOPPED) { running=(twai_start()==ESP_OK); if(running) syncNeeded(); }
    }
  }
  twai_message_t msg={};
  for (int i=0;i<32 && twai_receive(&msg,0)==ESP_OK;++i) {
    if (msg.extd || msg.rtr || msg.data_length_code!=8) continue;
    if (msg.identifier==0x200) {
      x_mm=signed32(read32(msg.data)); y_mm=signed32(read32(msg.data+4));
      haveXY=true; xyTime=millis(); ++rxXY;
    } else if (msg.identifier==0x201) {
      yaw_mrad=signed16(read16(msg.data)); navMode=msg.data[4]; navFlags=msg.data[5];
      navSeq=msg.data[6]; gpsAge=msg.data[7]; haveStatus=true; navTime=millis(); ++rxStatus;
    }
  }
}

void commandPoll() {
  // Optional fault injection (newline required): pause/resume only the wheel TX path.
  static char line[24]; static uint8_t n=0;
  for (int i=0;i<32 && Serial.available();++i) {
    char c=char(Serial.read());
    if(c=='\r') continue;
    if(c=='\n') {
      line[n]='\0';
      if(!strcmp(line,"pause")) paused=true;
      if(!strcmp(line,"resume") && paused) { paused=false; syncNeeded(); }
      n=0;
    } else if (n<sizeof(line)-1) line[n++]=c;
  }
}

bool readWheel(uint32_t now) {
  int c=0;
  if (!sensorReady || pcnt_unit_get_count(unit,&c)!=ESP_OK) {
    reportSpeed=0; syncNeeded(); return false;
  }
  uint32_t raw=uint32_t(c), dt=now-lastReadMs, delta=raw-lastRaw;
  // One-channel forward only. After a hardware/software fence, the first sample is baseline only.
  reportCount=signed32(raw);
  if (baseline || !dt) reportSpeed=0;
  else {
    double v=double(delta)*double(MM_PER_COUNT)*1000.0/dt;
    reportSpeed=(v>=32767.0)?32767:int16_t(v+0.5);
  }
  lastReadMs=now; lastRaw=raw; baseline=false;
  return true;
}
void sendWheel(bool ok) {
  if (!running || inFlight || paused) { ++txSkipped; return; }
  twai_message_t m={}; m.identifier=0x100; m.data_length_code=8; m.ss=1;
  put32(m.data,uint32_t(reportCount)); put16(m.data+4,uint16_t(reportSpeed));
  m.data[6]=wheelSeq; m.data[7]=(ok?1:0) | (resetPending?4:0); // bit1=0: direction unknown
  if (twai_transmit(&m,0)==ESP_OK) {
    inFlight=true; flightSync=resetPending && ok; flightGeneration=syncGeneration;
  } else ++txSkipped;
}

void num(char* dst, size_t n, bool known, int32_t value) {
  if(known) snprintf(dst,n,"%" PRId32,value); else dst[0]='\0';
}
void emitCSV(uint32_t now, bool wheelValid) {
  // 0x200 has no sequence: report independent latest-sample ages, never infer an atomic pair.
  uint32_t xyAge=now-xyTime, statAge=now-navTime;
  bool posFresh=running && haveXY && xyAge< NAV_EXPIRY;
  bool navFresh=running && haveStatus && statAge< NAV_EXPIRY;
  char x[16],y[16],yaw[12],mode[8],flags[8],age[8],ns[8],xa[16],na[16];
  bool positioned=posFresh && navFresh && (navFlags & 1u);
  num(x,sizeof x,positioned,x_mm); num(y,sizeof y,positioned,y_mm);
  num(yaw,sizeof yaw,navFresh && (navFlags & 2u),yaw_mrad); num(mode,sizeof mode,navFresh,navMode);
  num(flags,sizeof flags,navFresh,navFlags); num(age,sizeof age,navFresh,gpsAge);
  num(ns,sizeof ns,navFresh,navSeq);
  if(haveXY) snprintf(xa,sizeof xa,"%" PRIu32,xyAge); else xa[0]=0;
  if(haveStatus) snprintf(na,sizeof na,"%" PRIu32,statAge); else na[0]=0;
  char row[340];
  int n=snprintf(row,sizeof row,"%" PRIu32 ",%" PRId32 ",%d,%s,%s,%s,%s,%s,%s,%u,%u,%s,%s,%s,%s,%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%" PRIu32 ",%u\n",
    now, reportCount, int(reportSpeed),x,y,yaw,mode,flags,age,unsigned(posFresh&&navFresh),
    unsigned(wheelSeq),ns,xa,na,(INPUT_MODE_HALL?"HALL":"PWM"),txGood,txSkipped,rxXY,rxStatus,busOffs,serialDropped,txFailed,rxOverflow,unsigned(wheelValid));
  if (n>0 && size_t(n)<sizeof row && Serial.availableForWrite()>=n) Serial.write((const uint8_t*)row,n);
  else ++serialDropped;
}
#if ENABLE_OLED
// Bonus: 128x64 SSD1306, four-wire hardware SPI, classic ESP32 DevKit.
// GPIO5 is a strap pin; module must not force its level during reset.
// WROVER/PSRAM boards may reserve GPIO16/GPIO17. Do not blindly wire them.
constexpr int OLED_SCK=5, OLED_MOSI=23, OLED_RST=17, OLED_DC=16, OLED_CS=18;
constexpr uint32_t OLED_PERIOD=400;
Adafruit_SSD1306 oled(128,64,&SPI,OLED_DC,OLED_RST,OLED_CS,4000000UL);
bool oledReady=false;
uint32_t lastOled=0;

void oledBegin() {
  SPI.begin(OLED_SCK, -1, OLED_MOSI, OLED_CS); // do not use implicit default SPI pins
  oledReady=oled.begin(SSD1306_SWITCHCAPVCC,0,true,false); // our SPI already initialized
  if(!oledReady) {
    Serial.println("#OLED init FAIL, continuing CAN/CSV");
    return;
  }
  // SPI is write-only: a true result does not detect whether a panel is connected.
  Serial.println("#OLED buffer/init OK; physical panel not detected over SPI");
  oled.setTextSize(1); oled.setTextColor(SSD1306_WHITE); oled.setTextWrap(false);
  oled.clearDisplay(); oled.setCursor(0,0); oled.println("CE437 M3");
#if INPUT_MODE_HALL
  oled.println("HALL boot");
#else
  oled.println("PWM SIM boot");
#endif
  oled.display();
  lastOled=millis();
}
const char* oledMode(uint8_t m) {
  switch(m) {
    case 0: return "WAIT_FIX";
    case 1: return "GPS_TRACK";
    case 2: return "OUTAGE";
    case 3: return "RECOVERY";
    default: return "UNKNOWN";
  }
}
void serviceOLED(bool wheelValid) {
  uint32_t now=millis();
  if(!oledReady || uint32_t(now-lastOled)<OLED_PERIOD) return;
  lastOled=now;
  const bool xyFresh=running && haveXY && uint32_t(now-xyTime)<NAV_EXPIRY;
  const bool statusFresh=running && haveStatus && uint32_t(now-navTime)<NAV_EXPIRY;
  const bool link=xyFresh && statusFresh;
  const bool pos=link && (navFlags&1u), heading=statusFresh && (navFlags&2u);
  char line[24];
  oled.clearDisplay(); oled.setCursor(0,0);
  oled.println(INPUT_MODE_HALL?"CE437 M3 HALL":"CE437 M3 PWM SIM");
  if(statusFresh) {
    // GPS age flag is only current while nav status is fresh; 255 is saturated/unknown.
    if(gpsAge==255) snprintf(line,sizeof line,"CAN:%s A:SAT/?",link?"OK":"--");
    else snprintf(line,sizeof line,"CAN:%s A:%u.%us",link?"OK":"--",unsigned(gpsAge/10),unsigned(gpsAge%10));
  } else snprintf(line,sizeof line,"CAN:-- A:--");
  oled.println(line);
  if(statusFresh) snprintf(line,sizeof line,"%s G:%s%s",oledMode(navMode),(navFlags&4u)?"Y":"N",(navFlags&128u)?"!":"");
  else snprintf(line,sizeof line,"MODE:-- GPS:--");
  oled.println(line);
  if(wheelValid) snprintf(line,sizeof line,"N:%" PRId32,reportCount);
  else snprintf(line,sizeof line,"N:--");
  oled.println(line);
  if(wheelValid) snprintf(line,sizeof line,"V:%d mm/s",int(reportSpeed));
  else snprintf(line,sizeof line,"V:--");
  oled.println(line);
  if(pos) snprintf(line,sizeof line,"X:%" PRId32 " mm",x_mm);
  else snprintf(line,sizeof line,"X:--");
  oled.println(line);
  if(pos) snprintf(line,sizeof line,"Y:%" PRId32 " mm",y_mm);
  else snprintf(line,sizeof line,"Y:--");
  oled.println(line);
  if(heading) snprintf(line,sizeof line,"YAW:%d mrad",int(yaw_mrad));
  else snprintf(line,sizeof line,"YAW:--");
  oled.println(line);
  // Synchronous 1024-byte SPI transfer (~2.05 ms payload at 4 MHz), no delay,
  // no busy-loop awaiting panel. It runs at 2.5 Hz, NOT the 20 Hz sampling cadence.
  oled.display();
}
#endif

void begin() {
  Serial.setTxBufferSize(1024);
  Serial.begin(115200);
#if ENABLE_OLED
  oledBegin(); // before the PCNT/CAN timing loop starts
#endif
  sensorReady=startCounter();
  running=startCan();
  Serial.printf("#CE437 ESP32 M3 INPUT=%s PCNT=%s TWAI=%s; pause/resume + LF\n",
                INPUT_MODE_HALL?"HALL":"PWM",sensorReady?"OK":"FAIL",running?"OK":"FAIL");
  Serial.println(HEADER); lastHeader=ticker=lastReadMs=millis();
#if WEB_ENABLE
  ce437_web::start();
#endif
}
void poll() {
  commandPoll(); serviceCAN();
#if WEB_ENABLE
  ce437_web::reportStatus(); // comments only, same task as CSV
#endif
  uint32_t now=millis(), delta=now-ticker;
  if (delta>=PERIOD) {
    // Wrap-safe cadence. Do not burst old samples after scheduler stalls.
    uint32_t slots=delta/PERIOD; ticker+=slots*PERIOD; wheelSeq+=uint8_t(slots);
    txSkipped+=slots-1;
    bool ok=readWheel(now); sendWheel(ok);
    if (now-lastHeader>=5000 && Serial.availableForWrite()>int(strlen(HEADER)+2)) {
      Serial.println(HEADER); lastHeader=now;
    }
    emitCSV(now,ok);
#if WEB_ENABLE
    // Main loop owns all CAN/PCNT variables. Copy by value; network worker never
    // reads mutable speed_node globals. Every new sample overwrites the old one.
    ce437_web::TelemetrySnapshot snap{};
    snap.t_ms=now; snap.xy_received_ms=xyTime; snap.nav_received_ms=navTime;
    snap.count=reportCount; snap.x_mm=x_mm; snap.y_mm=y_mm;
    snap.speed_mm_s=reportSpeed; snap.yaw_mrad=yaw_mrad;
    snap.seq=wheelSeq; snap.nav_mode=navMode; snap.nav_flags=navFlags;
    snap.gps_age_100ms=gpsAge; snap.hall=INPUT_MODE_HALL;
    snap.running=running; snap.have_xy=haveXY; snap.have_nav=haveStatus;
    snap.wheel_valid=ok;
    ce437_web::submit(snap);
#endif
#if ENABLE_OLED
    serviceOLED(ok);
#endif
  }
  delay(1);
}
} // namespace speed_node
