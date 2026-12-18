/*
 * HH4 PS07 tool changer. Arduino-ESP32 3.x, USB Serial at 115200.
 * Bench and integrated modes share the updated handoff wiring.
 * Power up disarmed. SAVE CAL stores settings in NVS. CONFIG shows storage status.
 *
 * WiFi build: the same command set is also served over a WebSocket (port 81)
 * and the console page is served on port 80. USB serial keeps working in
 * parallel and is the fallback when WiFi is down. Both channels see all output.
 * Library needed: "WebSockets" by Markus Sattler (Library Manager).
 */
#include <Arduino.h>
#include <Preferences.h>
#include <stddef.h>
#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

// ---------------------------------------------------------------------------
// WiFi control link. Edit the constants below before flashing.
// ---------------------------------------------------------------------------
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include <WebSocketsServer.h>
#include <strings.h>
#include "index_html.h"
struct CalRecord;
struct MachineConfig;

constexpr char WIFI_SSID[]  = "YOUR_WIFI_SSID";
constexpr char WIFI_PASS[]  = "YOUR_WIFI_PASSWORD";
constexpr char AP_SSID[]    = "HH4-ToolChanger";   // fallback network if the router is not found
constexpr char AP_PASS[]    = "hh4-changeme";      // at least 8 characters
constexpr char WIFI_TOKEN[] = "change-me";         // the page must send this before commands are accepted
// false: a move already started is completed if the WiFi controller disappears.
// true : the firmware faults (stops) instead. Faulting mid-stroke can leave a tool half-latched.
constexpr bool FAULT_ON_LINK_LOSS = false;

constexpr size_t NET_LINE = 160;
struct Line { char s[NET_LINE]; };
QueueHandle_t inQ = nullptr, outQ = nullptr;      // inQ: net task -> loop task, outQ: loop task -> net task
volatile bool linkLostFlag = false;
volatile uint8_t wifiState = 0;                   // 0 connecting, 1 station, 2 access point, 3 station lost
volatile uint32_t wifiIp = 0;
bool authed[WEBSOCKETS_SERVER_CLIENT_MAX] = {};   // touched by the net task only
WebServer httpServer(80);
WebSocketsServer wsServer(81);

// Print target that writes to USB and queues complete lines for WiFi clients.
// Only the loop task may use it; the net task never calls it.
class Tee : public Print {
  char buf[NET_LINE];
  size_t n = 0;
  void feed(uint8_t c) {
    if (c == '\r') return;
    if (c == '\n' || n + 1 >= sizeof(buf)) {
      if (n && outQ) { Line l; memcpy(l.s, buf, n); l.s[n] = '\0'; xQueueSend(outQ, &l, 0); }
      n = 0;
      if (c == '\n') return;
    }
    buf[n++] = c;
  }
public:
  size_t write(uint8_t c) override { return write(&c, 1); }
  size_t write(const uint8_t *p, size_t len) override {
    Serial.write(p, len);
    for (size_t i = 0; i < len; ++i) feed(p[i]);
    return len;
  }
} Out;

void wsEvent(uint8_t num, WStype_t type, uint8_t *payload, size_t len) {
  if (num >= WEBSOCKETS_SERVER_CLIENT_MAX) return;
  if (type == WStype_CONNECTED) {
    authed[num] = false;
    wsServer.sendTXT(num, "HH4 WiFi link; send AUTH <token>");
  } else if (type == WStype_DISCONNECTED) {
    if (authed[num]) { authed[num] = false; linkLostFlag = true; }
  } else if (type == WStype_TEXT) {
    if (len == 0 || len >= NET_LINE) { wsServer.sendTXT(num, "Command too long"); return; }
    char buf[NET_LINE];
    memcpy(buf, payload, len);
    buf[len] = '\0';
    while (len && isspace(static_cast<unsigned char>(buf[len - 1]))) buf[--len] = '\0';
    if (!strcmp(buf, "PING")) { wsServer.sendTXT(num, "PONG"); return; }
    if (!strncasecmp(buf, "AUTH ", 5)) {
      if (strcmp(buf + 5, WIFI_TOKEN) != 0) { wsServer.sendTXT(num, "AUTH FAIL"); return; }
      // Newest controller wins: drop any other authenticated client.
      for (uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; ++i)
        if (i != num && authed[i]) { authed[i] = false; wsServer.disconnect(i); }
      authed[num] = true;
      wsServer.sendTXT(num, "AUTH OK");
      return;
    }
    // STOP is accepted from any client: it only moves the machine toward a safe state.
    if (!authed[num] && strcasecmp(buf, "STOP") != 0) { wsServer.sendTXT(num, "AUTH required"); return; }
    Line l;
    memcpy(l.s, buf, len + 1);
    if (xQueueSend(inQ, &l, 0) != pdTRUE) wsServer.sendTXT(num, "Controller queue full");
  }
}

void netTask(void *) {
  WiFi.persistent(false);
  WiFi.setHostname("hh4");
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  WiFi.setSleep(false);                            // lower latency; the board is USB powered
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  const uint32_t t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 15000) vTaskDelay(pdMS_TO_TICKS(200));
  if (WiFi.status() == WL_CONNECTED) {
    wifiState = 1; wifiIp = static_cast<uint32_t>(WiFi.localIP());
  } else {
    WiFi.mode(WIFI_AP);
    WiFi.softAP(AP_SSID, AP_PASS);
    wifiState = 2; wifiIp = static_cast<uint32_t>(WiFi.softAPIP());
  }
  MDNS.begin("hh4");
  MDNS.addService("http", "tcp", 80);
  httpServer.on("/", []() { httpServer.sendHeader("Cache-Control", "no-cache"); httpServer.send_P(200, "text/html", INDEX_HTML); });
  httpServer.begin();
  wsServer.begin();
  wsServer.onEvent(wsEvent);
  wsServer.enableHeartbeat(5000, 3000, 2);
  uint32_t lastCheck = 0;
  Line l;
  for (;;) {
    httpServer.handleClient();
    wsServer.loop();
    while (xQueueReceive(outQ, &l, 0) == pdTRUE)
      for (uint8_t i = 0; i < WEBSOCKETS_SERVER_CLIENT_MAX; ++i)
        if (authed[i]) wsServer.sendTXT(i, l.s);
    if (millis() - lastCheck > 1000) {
      lastCheck = millis();
      if (wifiState == 1 || wifiState == 3) {
        const bool up = WiFi.status() == WL_CONNECTED;
        wifiState = up ? 1 : 3;
        if (up) wifiIp = static_cast<uint32_t>(WiFi.localIP());
      }
    }
    vTaskDelay(1);
  }
}

void startNetwork() {
  inQ = xQueueCreate(8, sizeof(Line));
  outQ = xQueueCreate(32, sizeof(Line));
  xTaskCreate(netTask, "net", 10240, nullptr, 1, nullptr);
}

// PCB schematic nets, using raw GPIO numbers from the Glyph C6 pinout.
constexpr uint8_t MAG[] = {18, 19, 20, 21};   // J9 IN1..IN4: D18 D19 D20 SCK
constexpr uint8_t STEP = 22, DIR = 23;        // J4 STEP/DIR: MO/MI
constexpr uint8_t EN = 7, PWM = 6;            // J4 EN: D7; J10 PWM: D6
constexpr uint8_t ID[] = {3, 2, 1};           // Limit1..3: A3 A2 A1, MSB first
constexpr uint8_t TOP = 0, BOTTOM = 14;       // Limit4 / Limit5: A0 / D14
constexpr uint8_t IR = 4;                     // J2 Data_IR: SDA
constexpr uint8_t Z_MICROSTEP_DIVISOR = 8;    // J4 MS1/MS2 high, MS3 low
constexpr int IR_UNSET = -1;
constexpr uint8_t HALF_STEP[] = {1, 3, 2, 6, 4, 12, 8, 9};
constexpr uint8_t TOOL_FROM_CODE[] = {0, 3, 2, 4, 1, 255, 255, 255};

struct MachineConfig {
  int irActive = IR_UNSET; // Only SET IR or validated storage establishes polarity.
  uint32_t magStepUs = 3500;                 // Initial unloaded rate
  uint32_t irDebounceUs = 1500;
  int zUpLevel = -1;
  uint32_t zStepUs = 4000;
  uint16_t pitchMin = 0, pitchMax = 0, widthMin = 0, widthMax = 0;
  uint16_t approach = 0, seekMax = 0;        // Backlash take-up and search bound
  int16_t centerTrim = 0;                   // Half-steps from optical midpoint
  // A4988 STEP pulses at the PCB's 1/8 setting. Measure on the assembled lift.
  uint16_t zMin = 0, zMax = 0, zHomeMax = 0, zReleaseMax = 0;
  uint16_t openUs = 0, closeUs = 0, latchSettleMs = 0;
};
MachineConfig cfg;
enum Mode { DISARMED, BENCH, AUTO };
Mode mode = DISARMED;
volatile bool busy = false;
bool faulted = false, mapValid = false;
bool zEnabled = false, servoAttached = false, watchInputs = false;
bool heldKnown = false;
uint8_t phaseIndex = 0, held = 0;
uint16_t servoUs = 0;
int pocket = -1, returnPocket = -1;
int32_t magSteps = 0, lastLeading = 0;
uint8_t inventory[4] = {};
char inputLine[150];
size_t inputLength = 0;
bool inputOverflow = false;
void serviceSerial();

bool pressed(uint8_t pin) { return digitalRead(pin) == LOW; }

uint8_t idBits() {
  return (pressed(ID[0]) << 2) | (pressed(ID[1]) << 1) | pressed(ID[2]);
}
bool irActive() { return cfg.irActive >= 0 && digitalRead(IR) == cfg.irActive; }
bool topClear() { return pressed(TOP) && !pressed(BOTTOM); }

void setZEnabled(bool on) {
  if (on) {
    digitalWrite(EN, LOW);
    pinMode(EN, OUTPUT_OPEN_DRAIN);
    digitalWrite(EN, LOW);
  } else {
    // Release the active-low net. R6 pulls it to 3.3 V on the PCB.
    pinMode(EN, INPUT_PULLUP);
  }
  zEnabled = on;
}

void stopMagazine() {
  for (uint8_t pin : MAG) digitalWrite(pin, LOW);
}

void clearMap() {
  mapValid = false;
  pocket = -1;
  memset(inventory, 0, sizeof(inventory));
}

bool fault(const char *reason) {
  if (faulted) return false;
  faulted = true;
  digitalWrite(STEP, LOW);
  stopMagazine();
  if (mode != AUTO) setZEnabled(false);
  // In AUTO retain any existing Z hold and latch command.
  // A physical support is required before deliberately dropping Z hold.
  clearMap();
  heldKnown = false;
  Out.printf("FAULT %s | Z hold=%d | latch command=%u us\n",
                reason, zEnabled, servoUs);
  return false;
}

bool pauseUs(uint32_t interval) {
  const uint32_t start = micros();
  do {
    serviceSerial();
    if (faulted) return false;
    const uint32_t elapsed = micros() - start;
    if (elapsed >= interval) break;
    const uint32_t remaining = interval - elapsed;
    if (remaining > 1000) delay(1);
    else if (remaining > 30) delayMicroseconds(remaining > 200 ? 200 : remaining);
  } while (true);
  return true;
}

bool stableId(uint8_t &tool) {
  uint8_t bits = idBits();
  for (int sample = 1; sample < 5; ++sample) {
    if (!pauseUs(5000)) return false;
    if (idBits() != bits) return fault("Tool ID switches are unstable");
  }
  tool = TOOL_FROM_CODE[bits];
  if (tool == 255) return fault("Invalid tool ID code");
  return true;
}

bool stableIr(bool &active) {
  active = irActive();
  for (int attempt = 0; attempt < 4; ++attempt) {
    if (!pauseUs(cfg.irDebounceUs)) return false;
    bool next = irActive();
    if (next == active) return true;
    active = next;
  }
  return fault("IR input is unstable");
}

bool magazineStep(int direction) {
  if (mode == AUTO && !topClear()) return fault("Z_TOP required during carousel movement");
  phaseIndex = (phaseIndex + (direction > 0 ? 1 : 7)) & 7;
  uint8_t mask = HALF_STEP[phaseIndex];
  for (int i = 0; i < 4; ++i) digitalWrite(MAG[i], (mask >> i) & 1);
  magSteps += direction;
  return pauseUs(cfg.magStepUs);
}

bool seekIr(bool desired, uint16_t maxSteps, int32_t &edge) {
  // Stop stepping briefly at a candidate edge and confirm it at rest.
  for (uint16_t i = 0; i < maxSteps; ++i) {
    if (!magazineStep(1)) return false;
    if (irActive() != desired) continue;
    if (!pauseUs(cfg.irDebounceUs)) return false;
    if (irActive() == desired) {
      edge = magSteps;
      return true;
    }
  }
  return fault(desired ? "IR opening not found" : "IR opening did not end");
}

bool advanceIndex(bool first, uint16_t &pitch) {
  bool active;
  if (!stableIr(active)) return false;
  if (!first && !active) return fault("Carousel left the indexed opening");
  int32_t leading = 0, trailing = 0, ignored = 0;
  if (active && !seekIr(false, cfg.widthMax + cfg.approach, ignored)) return false;
  if (!seekIr(true, first ? cfg.seekMax : cfg.pitchMax, leading)) return false;
  if (!first) {
    int32_t interval = leading - lastLeading;
    if (interval < cfg.pitchMin || interval > cfg.pitchMax)
      return fault("IR pitch outside calibrated window");
    pitch = interval;
  }
  if (!seekIr(false, cfg.widthMax, trailing)) return false;
  const int32_t width = trailing - leading;
  if (width < cfg.widthMin || width > cfg.widthMax)
    return fault("IR width outside calibrated window");
  const int32_t offset = width / 2 + cfg.centerTrim;
  if (offset <= 0 || offset >= width) return fault("IR center trim is outside opening");

  // Overshoot in reverse and finish forward to take up drivetrain play.
  for (int32_t i = 0; i < width - offset + cfg.approach; ++i)
    if (!magazineStep(-1)) return false;
  for (uint16_t i = 0; i < cfg.approach; ++i)
    if (!magazineStep(1)) return false;
  if (!stableIr(active)) return false;
  if (!active) return fault("IR inactive after centering");
  lastLeading = leading;
  return pauseUs(80000);
}

bool zMove(bool up, uint16_t maximum, uint16_t minimum, bool seekEndpoint) {
  const uint8_t target = up ? TOP : BOTTOM;
  const uint8_t origin = up ? BOTTOM : TOP;
  if (pressed(TOP) && pressed(BOTTOM)) return fault("Both Z endpoints are pressed");
  if (pressed(target)) {
    if (!pauseUs(15000)) return false;
    if (pressed(target) && !pressed(origin)) {
      if (seekEndpoint && minimum == 0) {
        setZEnabled(true);
        return true;
      }
      Out.println("Z already at requested endpoint");
      return !seekEndpoint || fault("Z destination was already pressed at stroke start");
    }
  }

  bool originReleased = !pressed(origin);
  uint32_t originTransition = millis();
  bool lastOrigin = !originReleased;
  digitalWrite(STEP, LOW);
  digitalWrite(DIR, up ? cfg.zUpLevel : !cfg.zUpLevel);
  setZEnabled(true);
  if (!pauseUs(3000)) return false;
  const uint32_t started = millis();
  for (uint16_t count = 0; ; ++count) {
    if (millis() - started > 45000) return fault("Z motion timed out");
    if (pressed(TOP) && pressed(BOTTOM)) return fault("Both Z endpoints are pressed");
    if (pressed(target)) {
      // Pause immediately at a raw edge, then debounce without stepping.
      if (!pauseUs(15000)) return false;
      if (pressed(target)) {
        if (pressed(origin)) return fault("Z switches overlap");
        if (seekEndpoint && count < minimum) return fault("Z endpoint arrived early");
        if (mode == BENCH) setZEnabled(false);
        Out.printf("Z endpoint after %u pulses\n", count);
        return true;
      }
    }
    const bool originNow = pressed(origin);
    if (originNow != lastOrigin) originTransition = millis();
    lastOrigin = originNow;
    if (millis() - originTransition >= 10) {
      if (!originNow) originReleased = true;
      else if (seekEndpoint && originReleased)
        return fault("Z origin switch reasserted during travel");
    }
    if (seekEndpoint && originNow && !originReleased && count >= cfg.zReleaseMax)
      return fault("Z origin switch did not release");
    if (count == maximum) break;
    digitalWrite(STEP, HIGH);
    delayMicroseconds(4);
    digitalWrite(STEP, LOW);
    if (!pauseUs(cfg.zStepUs)) return false;
  }
  if (seekEndpoint) return fault("Z endpoint missed within pulse limit");
  setZEnabled(false);
  Out.printf("Z jog completed %u pulses\n", maximum);
  return true;
}

bool servoCommand(uint16_t pulse) {
  if (!servoAttached) {
    if (!ledcAttach(PWM, 50, 14)) return fault("Servo PWM attach failed");
    servoAttached = true;
  }
  if (!ledcWrite(PWM, (uint32_t(pulse) * 16384 + 10000) / 20000))
    return fault("Servo PWM write failed");
  servoUs = pulse;
  Out.printf("Latch commanded %u us\n", pulse);
  return pauseUs(uint32_t(cfg.latchSettleMs ? cfg.latchSettleMs : 350) * 1000);
}

bool verifyTool(uint8_t expected, const char *message) {
  uint8_t actual;
  if (!stableId(actual)) return false;
  if (actual == expected) return true;
  Out.printf("Expected tool=%u, sensed=%u (0 means empty)\n", expected, actual);
  return fault(message);
}

bool scanInventory() {
  if (!topClear()) return fault("Scan requires Z_TOP active and Z_BOTTOM released");
  clearMap();
  magSteps = 0;
  uint16_t pitch = 0;
  if (!advanceIndex(true, pitch)) return false;
  int32_t firstLeading = lastLeading;
  uint8_t seen = 0;
  for (int i = 0; i < 4; ++i) {
    uint8_t tool;
    if (!stableId(tool)) return false;
    if (tool && (seen & (1 << tool))) return fault("Duplicate tool in inventory");
    seen |= 1 << tool;
    inventory[i] = tool;
    Out.printf("Scanned P%d tool=%u\n", i + 1, tool);
    if (!advanceIndex(false, pitch)) return false;
  }
  const int32_t turn = lastLeading - firstLeading;
  if (turn < 4L * cfg.pitchMin || turn > 4L * cfg.pitchMax)
    return fault("Four-pocket turn outside calibrated window");
  if (!verifyTool(inventory[0], "Wrap scan disagrees with first pocket")) return false;
  pocket = 0;
  mapValid = true;
  Out.printf("Scan done at P1, four pitches = %ld half-steps\n", (long)turn);
  return true;
}

bool goToPocket(int destination) {
  if (!topClear()) return fault("Carousel requires Z_TOP");
  while (pocket != destination) {
    uint16_t pitch;
    if (!advanceIndex(false, pitch)) return false;
    pocket = (pocket + 1) % 4;
  }
  bool active;
  if (!stableIr(active)) return false;
  return active || fault("IR inactive at selected pocket");
}

bool moveStroke(bool up) {
  if (!(up ? pressed(BOTTOM) && !pressed(TOP) : topClear()))
    return fault("Z stroke must start at the opposite endpoint");
  return zMove(up, cfg.zMax, cfg.zMin, true);
}

int toolPocket(int tool) {
  for (int i = 0; i < 4; ++i) if (inventory[i] == tool) return i;
  return -1;
}

bool pickTool(int tool) {
  int source = toolPocket(tool);
  if (!goToPocket(source) || !verifyTool(tool, "Wrong tool at source") ||
      !servoCommand(cfg.openUs) || !moveStroke(false) ||
      !servoCommand(cfg.closeUs) || !moveStroke(true) ||
      !verifyTool(0, "Source is not empty after pickup")) return false;
  inventory[source] = 0;
  heldKnown = true;
  held = tool;
  returnPocket = source;
  Out.printf("HELD T%d | source P%d verified empty\n", tool, source + 1);
  return true;
}

bool returnTool(int destination) {
  if (!goToPocket(destination) || !verifyTool(0, "Destination physically occupied") ||
      !moveStroke(false) || !servoCommand(cfg.openUs) || !moveStroke(true) ||
      !verifyTool(held, "Destination tool ID disagrees after return")) return false;
  inventory[destination] = held;
  Out.printf("RETURNED T%u to P%d\n", held, destination + 1);
  held = 0;
  returnPocket = -1;
  return true;
}

void readInputs() {
  uint8_t bits = idBits();
  uint8_t tool = TOOL_FROM_CODE[bits];
  Out.printf("ID=%d%d%d (%s%u) TOP=%d BOTTOM=%d IR_raw=%d IR_active=",
                !!(bits & 4), !!(bits & 2), !!(bits & 1),
                tool == 255 ? "invalid " : tool == 0 ? "empty " : "T", tool,
                pressed(TOP), pressed(BOTTOM), digitalRead(IR));
  if (cfg.irActive < 0) Out.println("unset");
  else Out.println(irActive() ? "1" : "0");
}

void showStatus() {
  const char *modeName = mode == AUTO ? "AUTO" : mode == BENCH ? "BENCH" : "DISARMED";
  Out.printf("Mode=%s fault=%d map=%d pocket=%d Zhold=%d latch=%u us held=",
                modeName, faulted, mapValid, pocket + 1, zEnabled, servoUs);
  if (!heldKnown) Out.println("UNKNOWN");
  else Out.println(held);
  readInputs();
}

// One C6 record. Bump the version for layout or mechanical unit changes.
struct CalRecord {
  uint32_t magic = 0x48483443, version = 1, microsteps = Z_MICROSTEP_DIVISOR;
  MachineConfig values;
  uint32_t crc = 0;
};
static_assert(sizeof(MachineConfig) == 48 && sizeof(CalRecord) == 64,
              "Update calibration layout and version");
const char *calState = "DEFAULTS";
bool legacyIrPending = false;

uint32_t calCrc(const CalRecord &r) {
  const uint8_t *bytes = reinterpret_cast<const uint8_t *>(&r);
  uint32_t crc = 0xffffffffu;
  for (size_t i = 0; i < offsetof(CalRecord, crc); ++i) {
    crc ^= bytes[i];
    for (int bit = 0; bit < 8; ++bit)
      crc = (crc >> 1) ^ ((crc & 1) ? 0xedb88320u : 0u);
  }
  return ~crc;
}

// A whole unset group is allowed during bench commissioning. Mixed groups fail.
bool validCal(const MachineConfig &c) {
  const bool magEmpty = !(c.pitchMin || c.pitchMax || c.widthMin || c.widthMax ||
                          c.approach || c.seekMax || c.centerTrim);
  const bool magOK = c.pitchMin >= 20 && c.pitchMin <= c.pitchMax &&
    c.pitchMax <= c.seekMax && c.seekMax <= 6000 && c.widthMin >= 4 &&
    c.widthMin <= c.widthMax && c.widthMax <= 3000 && c.approach >= 1 &&
    c.approach <= 400 && c.widthMax + c.approach < c.pitchMin &&
    labs(c.centerTrim) <= 1000 && labs(c.centerTrim) < c.widthMin / 2;
  const bool zEmpty = !(c.zMin || c.zMax || c.zHomeMax || c.zReleaseMax);
  const bool zOK = c.zReleaseMax >= 1 && c.zReleaseMax < c.zMin &&
    c.zMin <= c.zMax && c.zMax <= 10000 && c.zHomeMax >= 1 && c.zHomeMax <= c.zMax;
  const bool latchEmpty = !(c.openUs || c.closeUs || c.latchSettleMs);
  const bool latchOK = c.openUs >= 900 && c.openUs <= 2100 &&
    c.closeUs >= 900 && c.closeUs <= 2100 && c.openUs != c.closeUs &&
    c.latchSettleMs >= 50 && c.latchSettleMs <= 3000;
  return (c.irActive == IR_UNSET || c.irActive == HIGH || c.irActive == LOW) &&
    c.irDebounceUs >= 100 && c.irDebounceUs <= 20000 &&
    c.magStepUs >= 1500 && c.magStepUs <= 20000 &&
    c.zStepUs >= 1500 && c.zStepUs <= 20000 &&
    (c.zUpLevel == -1 || c.zUpLevel == HIGH || c.zUpLevel == LOW) &&
    (magEmpty || magOK) && (zEmpty || zOK) && (latchEmpty || latchOK);
}

// Rev3 stored implicit HIGH and explicit HIGH identically under "cal".
constexpr char CAL_KEY[] = "cal-explicit";
bool readCal(Preferences &store, const char *key, CalRecord &r) {
  return store.getBytesLength(key) == sizeof(r) &&
    store.getBytes(key, &r, sizeof(r)) == sizeof(r) &&
    r.magic == 0x48483443 && r.version == 1 && r.microsteps == Z_MICROSTEP_DIVISOR &&
    r.crc == calCrc(r) && validCal(r.values);
}

void loadCalibration() {
  Preferences store;
  CalRecord r;
  cfg = MachineConfig{};
  legacyIrPending = false;
  if (!store.begin("hh4-atc", false)) { calState = "NVS_ERROR"; return; }
  const bool legacy = !store.isKey(CAL_KEY);
  const char *key = legacy ? "cal" : CAL_KEY;
  if (!store.isKey(key)) calState = "DEFAULTS";
  else if (!readCal(store, key, r)) calState = "INVALID";
  else if (legacy && r.values.irActive == HIGH) {
    cfg = r.values;
    cfg.irActive = IR_UNSET;
    legacyIrPending = true;
    calState = "VERIFY_IR";
  } else { cfg = r.values; calState = "LOADED"; }
  store.end();
}

void showCalStatus() {
  if (readyForAuto()) Out.println("CAL completeness=COMPLETE");
  else Out.printf("CAL completeness=PARTIAL missing=%s%s%s%s%s\n",
                  cfg.irActive == IR_UNSET ? " IR" : "",
                  !cfg.pitchMin ? " MAG" : "",
                  cfg.zUpLevel < 0 ? " ZDIR" : "",
                  !cfg.zMin ? " Z" : "",
                  !cfg.openUs || !cfg.closeUs ? " LATCH" : "");
  // Preserve the existing SAVE CAL completion line for older clients.
  Out.printf("CAL storage=%s\n", calState);
}

void saveCalibration() {
  if (mode != DISARMED) { Out.println("Disarm before SAVE CAL"); return; }
  if (legacyIrPending) {
    Out.println("Use SET IR HIGH or SET IR LOW before SAVE CAL. Legacy calibration retained.");
    return;
  }
  if (!validCal(cfg)) { Out.println("Invalid calibration"); return; }
  CalRecord r, check;
  r.values = cfg;
  r.crc = calCrc(r);
  Preferences store;
  bool verified = false;
  if (store.begin("hh4-atc", false)) {
    bool same = store.isKey(CAL_KEY) && readCal(store, CAL_KEY, check) && !memcmp(&r, &check, sizeof(r));
    verified = same || (store.putBytes(CAL_KEY, &r, sizeof(r)) == sizeof(r) &&
                        readCal(store, CAL_KEY, check) && !memcmp(&r, &check, sizeof(r)));
    // Retire the old snapshot only after readback, so it cannot reappear later.
    if (verified && store.isKey("cal")) verified = store.remove("cal");
    store.end();
  }
  calState = verified ? "SAVED" : "SAVE_ERROR";
  if (verified) showCalStatus();
  else Out.println("CAL save failed; check NVS and retry");
}


void showConfig() {
  Out.printf("IR active level=%d | debounce=%lu us | MAG step=%lu us\n",
                cfg.irActive, (unsigned long)cfg.irDebounceUs, (unsigned long)cfg.magStepUs);
  Out.printf("MAG pitch=%u..%u width=%u..%u approach=%u seek=%u trim=%d\n",
                cfg.pitchMin, cfg.pitchMax, cfg.widthMin, cfg.widthMax,
                cfg.approach, cfg.seekMax, cfg.centerTrim);
  Out.printf("Z up=%d period=%lu us stroke=%u..%u homeMax=%u releaseMax=%u\n",
                cfg.zUpLevel, (unsigned long)cfg.zStepUs, cfg.zMin, cfg.zMax,
                cfg.zHomeMax, cfg.zReleaseMax);
  Out.printf("A4988 PCB microstepping=1/%u (fixed by MS1/MS2/MS3)\n", Z_MICROSTEP_DIVISOR);
  showCalStatus();
  Out.printf("LATCH open=%u close=%u settle=%u ms\n",
                cfg.openUs, cfg.closeUs, cfg.latchSettleMs);
}

void showWifi() {
  static const char *const names[] = {"connecting", "station", "access point (fallback)", "station lost, retrying"};
  Out.printf("WiFi %s ip=%s host=hh4.local http=:80 ws=:81\n", names[wifiState & 3], IPAddress(wifiIp).toString().c_str());
}

void help() {
  Out.println(
    "HELP | PINS | STATUS | READ | WATCH ON/OFF | CONFIG | LIST | WIFI\n"
    "ARM BENCH | ARM AUTO CONFIRM | DISARM CONFIRM | STOP | RECOVER CONFIRM\n"
    "SAVE CAL (disarmed, saves current settings to NVS)\n"
    "SET IR HIGH/LOW [debounce_us] | SET MAG_US <us>\n"
    "SET MAG <pitchMin> <pitchMax> <widthMin> <widthMax> <approach> <seekMax> <trim>\n"
    "SET ZDIR HIGH/LOW | SET Z_US <us>\n"
    "SET Z <strokeMin> <strokeMax> <homeMax> <releaseMax>\n"
    "SET LATCH <open_us> <closed_us> <settle_ms>\n"
    "BENCH: MAG JOG/TRACE FWD/REV <steps> | MAG OFF\n"
    "BENCH: Z JOG UP/DOWN <pulses> | LATCH US <pulse_us> | LATCH OPEN/CLOSE/OFF\n"
    "BENCH: OUT IN1/IN2/IN3/IN4/STEP/DIR 0/1 (drivers disconnected)\n"
    "AUTO: INIT | Z HOME CONFIRM | SCAN | GOTO Pn | RESET MAP\n"
    "AUTO: PICK Tn | RETURN [Pn] | TRANSFER Tn Pn | CHANGE Tn");
}

long parseNumber(const char *s, long min, long max) {
  if (!s || !*s) return LONG_MIN;
  char *end;
  long n = strtol(s, &end, 10);
  return *end || n < min || n > max ? LONG_MIN : n;
}

int numberTag(const char *s, char prefix) {
  if (!s || s[0] != prefix || s[1] < '1' || s[1] > '4' || s[2]) return -1;
  return s[1] - '0';
}

void configCommand(int argc, char **a) {
  if (mode == AUTO) {
    Out.println("Disarm before changing AUTO calibration");
    return;
  }
  if ((argc == 3 || argc == 4) && !strcmp(a[1], "IR")) {
    long delayUs = argc == 4 ? parseNumber(a[3], 100, 20000) : cfg.irDebounceUs;
    int level = !strcmp(a[2], "HIGH") ? HIGH : !strcmp(a[2], "LOW") ? LOW : -1;
    if (level < 0 || delayUs == LONG_MIN) { Out.println("Invalid IR setting"); return; }
    cfg.irActive = level;
    legacyIrPending = false;
    cfg.irDebounceUs = delayUs;
  } else if (argc == 3 && !strcmp(a[1], "ZDIR")) {
    int level = !strcmp(a[2], "HIGH") ? HIGH : !strcmp(a[2], "LOW") ? LOW : -1;
    if (level < 0) { Out.println("Use HIGH or LOW"); return; }
    cfg.zUpLevel = level;
  } else if (argc == 3 && (!strcmp(a[1], "MAG_US") || !strcmp(a[1], "Z_US"))) {
    long interval = parseNumber(a[2], 1500, 20000);
    if (interval == LONG_MIN) { Out.println("Use 1500..20000 us"); return; }
    if (!strcmp(a[1], "MAG_US")) cfg.magStepUs = interval;
    else cfg.zStepUs = interval;
  } else if (argc == 9 && !strcmp(a[1], "MAG")) {
    long pMin = parseNumber(a[2], 20, 6000), pMax = parseNumber(a[3], 20, 6000);
    long wMin = parseNumber(a[4], 4, 3000), wMax = parseNumber(a[5], 4, 3000);
    long approach = parseNumber(a[6], 1, 400), seek = parseNumber(a[7], 20, 6000);
    long trim = parseNumber(a[8], -1000, 1000);
    if (pMin == LONG_MIN || pMax == LONG_MIN || wMin == LONG_MIN ||
        wMax == LONG_MIN || approach == LONG_MIN || seek == LONG_MIN ||
        trim == LONG_MIN || pMin > pMax || wMin > wMax || wMax + approach >= pMin ||
        seek < pMax || labs(trim) >= wMin / 2) {
      Out.println("Invalid MAG calibration values"); return;
    }
    cfg.pitchMin = pMin; cfg.pitchMax = pMax;
    cfg.widthMin = wMin; cfg.widthMax = wMax; cfg.approach = approach;
    cfg.seekMax = seek; cfg.centerTrim = trim;
  } else if (argc == 6 && !strcmp(a[1], "Z")) {
    long minimum = parseNumber(a[2], 1, 10000), maximum = parseNumber(a[3], 1, 10000);
    long home = parseNumber(a[4], 1, 10000), release = parseNumber(a[5], 1, 10000);
    if (minimum == LONG_MIN || maximum == LONG_MIN || home == LONG_MIN ||
        release == LONG_MIN || minimum > maximum || release >= minimum || home > maximum) {
      Out.println("Invalid Z calibration values"); return;
    }
    cfg.zMin = minimum; cfg.zMax = maximum;
    cfg.zHomeMax = home; cfg.zReleaseMax = release;
  } else if (argc == 5 && !strcmp(a[1], "LATCH")) {
    long open = parseNumber(a[2], 900, 2100), close = parseNumber(a[3], 900, 2100);
    long settle = parseNumber(a[4], 50, 3000);
    if (open == LONG_MIN || close == LONG_MIN || open == close || settle == LONG_MIN) {
      Out.println("Invalid LATCH calibration values"); return;
    }
    cfg.openUs = open; cfg.closeUs = close; cfg.latchSettleMs = settle;
  } else {
    Out.println("Invalid SET syntax; see HELP");
    return;
  }
  calState = legacyIrPending ? "VERIFY_IR" : "UNSAVED";
  showConfig();
}

void benchCommand(int argc, char **a) {
  if (argc == 4 && !strcmp(a[0], "MAG") &&
      (!strcmp(a[1], "JOG") || !strcmp(a[1], "TRACE"))) {
    int direction = !strcmp(a[2], "FWD") ? 1 : !strcmp(a[2], "REV") ? -1 : 0;
    long steps = parseNumber(a[3], 1, 5500);
    const bool trace = !strcmp(a[1], "TRACE");
    if (!direction || steps == LONG_MIN || (trace && cfg.irActive < 0)) {
      Out.println("Use MAG JOG/TRACE FWD/REV 1..5500; SET IR first for TRACE");
      return;
    }
    struct Edge { int step; bool active; };
    Edge edges[24];
    int edgeCount = 0;
    bool previous = irActive(), overflow = false;
    Out.printf("MAG start IR_raw=%d active=%d\n", digitalRead(IR), previous);
    for (int i = 1; i <= steps; ++i) {
      if (!magazineStep(direction)) return;
      if (!trace || irActive() == previous) continue;
      if (!pauseUs(cfg.irDebounceUs)) return;
      if (irActive() != previous) {
        previous = !previous;
        if (edgeCount < 24) edges[edgeCount++] = {i, previous};
        else overflow = true;
      }
    }
    stopMagazine();
    for (int i = 0; i < edgeCount; ++i)
      Out.printf("TRACE %s step=%d\n", edges[i].active ? "LEAD" : "TRAIL", edges[i].step);
    if (overflow) Out.println("TRACE buffer full; repeat with fewer steps");
    Out.printf("MAG completed %ld half-steps\n", steps);
  } else if (argc == 2 && !strcmp(a[0], "MAG") && !strcmp(a[1], "OFF")) {
    stopMagazine();
    Out.println("Magazine coils released");
  } else if (argc == 4 && !strcmp(a[0], "Z") && !strcmp(a[1], "JOG")) {
    bool up = !strcmp(a[2], "UP");
    long steps = parseNumber(a[3], 1, 2500);
    if ((!up && strcmp(a[2], "DOWN")) || steps == LONG_MIN || cfg.zUpLevel < 0) {
      Out.println("SET ZDIR first; use Z JOG UP/DOWN 1..2500"); return;
    }
    zMove(up, steps, 0, false);
  } else if (argc == 3 && !strcmp(a[0], "LATCH") && !strcmp(a[1], "US")) {
    long pulse = parseNumber(a[2], 900, 2100);
    if (pulse == LONG_MIN) { Out.println("Use LATCH US 900..2100"); return; }
    servoCommand(pulse);
  } else if (argc == 2 && !strcmp(a[0], "LATCH") &&
             (!strcmp(a[1], "OPEN") || !strcmp(a[1], "CLOSE"))) {
    uint16_t pulse = !strcmp(a[1], "OPEN") ? cfg.openUs : cfg.closeUs;
    if (pulse) servoCommand(pulse);
    else Out.println("Calibrate with LATCH US, then SET LATCH first");
  } else if (argc == 2 && !strcmp(a[0], "LATCH") && !strcmp(a[1], "OFF")) {
    if (servoAttached) ledcDetach(PWM);
    servoAttached = false;
    servoUs = 0;
    digitalWrite(PWM, LOW);
    pinMode(PWM, OUTPUT);
    Out.println("Latch PWM off");
  } else if (argc == 3 && !strcmp(a[0], "OUT")) {
    const char *names[] = {"IN1", "IN2", "IN3", "IN4", "STEP", "DIR"};
    const uint8_t pins[] = {MAG[0], MAG[1], MAG[2], MAG[3], STEP, DIR};
    long level = parseNumber(a[2], 0, 1);
    for (size_t i = 0; level != LONG_MIN && i < 6; ++i) {
      if (strcmp(a[1], names[i])) continue;
      digitalWrite(pins[i], level);
      Out.printf("GPIO%u=%ld\n", pins[i], level);
      return;
    }
    Out.println("Use OUT IN1/IN2/IN3/IN4/STEP/DIR 0/1");
  } else {
    Out.println("Unknown BENCH command; see HELP");
  }
}

bool readyForAuto() {
  return validCal(cfg) && cfg.irActive != IR_UNSET && cfg.pitchMin && cfg.zUpLevel >= 0 &&
         cfg.zMin && cfg.openUs && cfg.closeUs;
}

void autoCommand(int argc, char **a) {
  if (argc == 3 && !strcmp(a[0], "Z") && !strcmp(a[1], "HOME") &&
      !strcmp(a[2], "CONFIRM")) {
    if (held || !heldKnown) { Out.println("Home requires a confirmed empty spindle"); return; }
    clearMap();
    if (zMove(true, cfg.zHomeMax, 0, true)) Out.println("At Z_TOP");
    return;
  }
  if (argc == 1 && (!strcmp(a[0], "INIT") || !strcmp(a[0], "SCAN"))) {
    if (!heldKnown || held) { Out.println("Scan requires an empty spindle"); return; }
    if (!strcmp(a[0], "INIT")) {
      clearMap();
      if (!zMove(true, cfg.zHomeMax, 0, true) || !servoCommand(cfg.openUs)) return;
    }
    scanInventory();
    return;
  }
  if (!mapValid || !heldKnown) {
    Out.println("Run INIT or SCAN with an empty spindle first"); return;
  }
  if (!strcmp(a[0], "GOTO") && argc == 2) {
    int p = numberTag(a[1], 'P');
    if (p < 0) { Out.println("Use GOTO P1..P4"); return; }
    if (goToPocket(p - 1)) Out.printf("At P%d\n", p);
  } else if (!strcmp(a[0], "RETURN") && (argc == 1 || argc == 2)) {
    int p = argc == 1 ? returnPocket : numberTag(a[1], 'P') - 1;
    if (!held || p < 0 || inventory[p] != 0) {
      Out.println("RETURN requires a held tool and empty destination"); return;
    }
    returnTool(p);
  } else if ((!strcmp(a[0], "PICK") && argc == 2) ||
             (!strcmp(a[0], "TRANSFER") && argc == 3) ||
             (!strcmp(a[0], "CHANGE") && argc == 2)) {
    int tool = numberTag(a[1], 'T');
    bool change = !strcmp(a[0], "CHANGE");
    if (tool < 0) { Out.println("Use T1..T4"); return; }
    if (change && tool == held) { Out.println("Requested tool already held"); return; }
    if (toolPocket(tool) < 0) { Out.println("Requested tool absent from map"); return; }
    if (held) {
      if (!change || returnPocket < 0 || inventory[returnPocket] != 0) {
        Out.println("Held tool must be returned to an empty pocket first"); return;
      }
      if (!returnTool(returnPocket)) return;
    }
    int p = argc == 3 ? numberTag(a[2], 'P') - 1 : -1;
    if (argc == 3 && (p < 0 || inventory[p] != 0)) {
      Out.println("TRANSFER destination must be a valid empty pocket"); return;
    }
    if (p >= 0 && (!goToPocket(p) || !verifyTool(0, "Transfer destination physically occupied")))
      return;
    if (pickTool(tool) && p >= 0) returnTool(p);
  } else {
    Out.println("Unknown AUTO command; see HELP");
  }
}

void dispatch(char *line) {
  char *a[12];
  int argc = 0;
  char *cursor = nullptr;
  for (char *token = strtok_r(line, " \t", &cursor); token;
       token = strtok_r(nullptr, " \t", &cursor)) {
    if (argc == 12) { Out.println("Too many arguments"); return; }
    for (char *c = token; *c; ++c) *c = toupper(static_cast<unsigned char>(*c));
    a[argc++] = token;
  }
  if (!argc) return;
  if (argc == 1 && !strcmp(a[0], "STOP")) { fault("Serial STOP"); return; }
  if (busy) { Out.println("BUSY; STOP is available"); return; }

  if (argc == 1 && !strcmp(a[0], "HELP")) { help(); return; }
  if (argc == 1 && !strcmp(a[0], "PINS")) {
    Out.println("J9 ULN2003 IN1..4 = D18/18 D19/19 D20/20 SCK/21; 5 V motor supply");
    Out.println("J4 A4988 STEP=MO/22 DIR=MI/23 EN=D7/7 (active LOW); VMOT=12 V");
    Out.printf("J4 MS1=HIGH MS2=HIGH MS3=LOW (1/%u); RESET/SLEEP=HIGH\n", Z_MICROSTEP_DIVISOR);
    Out.println("J10 servo PWM=D6/6; J5/J6/J7 ID[MSB..LSB]=A3/3 A2/2 A1/1");
    Out.println("J8 Limit4=TOP; J13 Limit5=BOTTOM; limit contacts NO to signal, COM to GND");
    Out.println("J2 Data_IR=SDA/4; 3.3 V sensor supply; verify polarity with READ and SET IR HIGH/LOW");
    // Keep this line last for the web terminal's PINS completion matcher.
    Out.println("Z_TOP=A0/0 Z_BOTTOM=D14/14 INDEX_IR=SDA/4");
    return;
  }
  if (argc == 1 && !strcmp(a[0], "WIFI")) { showWifi(); return; }
  if (argc == 1 && !strcmp(a[0], "STATUS")) { showStatus(); return; }
  if (argc == 1 && !strcmp(a[0], "READ")) { readInputs(); return; }
  if (argc == 1 && !strcmp(a[0], "CONFIG")) { showConfig(); return; }
  if (argc == 1 && !strcmp(a[0], "LIST")) {
    if (!mapValid) Out.println("Inventory invalid; scan required");
    else for (int i = 0; i < 4; ++i) {
      if (inventory[i]) Out.printf("P%d: T%u\n", i + 1, inventory[i]);
      else Out.printf("P%d: EMPTY\n", i + 1);
    }
    return;
  }
  if (argc == 2 && !strcmp(a[0], "WATCH")) {
    if (!strcmp(a[1], "ON")) { watchInputs = true; readInputs(); }
    else if (!strcmp(a[1], "OFF")) watchInputs = false;
    else Out.println("Use WATCH ON or WATCH OFF");
    return;
  }
  if (argc == 2 && !strcmp(a[0], "DISARM") && !strcmp(a[1], "CONFIRM")) {
    // Operator has secured the Z assembly before releasing torque.
    mode = DISARMED;
    heldKnown = false;
    clearMap();
    digitalWrite(STEP, LOW);
    setZEnabled(false);
    stopMagazine();
    Out.println("DISARMED; Z hold released; latch command retained");
    return;
  }
  if (argc == 2 && !strcmp(a[0], "RECOVER") && !strcmp(a[1], "CONFIRM")) {
    // No movement on recovery. Retain Z hold and latch output if active.
    faulted = false;
    mode = DISARMED;
    heldKnown = false;
    clearMap();
    Out.println("Fault cleared, disarmed. Inspect the mechanism before ARM.");
    return;
  }
  if (faulted) { Out.println("FAULT; inspect hardware, then RECOVER CONFIRM"); return; }
  if (argc == 2 && !strcmp(a[0], "SAVE") && !strcmp(a[1], "CAL")) { saveCalibration(); return; }
  if (!strcmp(a[0], "SET")) { configCommand(argc, a); return; }
  if (!strcmp(a[0], "ARM")) {
    if (mode != DISARMED) { Out.println("Disarm before switching modes"); return; }
    if (argc == 2 && !strcmp(a[1], "BENCH") && !zEnabled) {
      mode = BENCH;
      Out.println("BENCH armed; use isolated, unloaded mechanisms");
    } else if (argc == 3 && !strcmp(a[1], "AUTO") && !strcmp(a[2], "CONFIRM")) {
      if (!readyForAuto()) { Out.println("Calibrate IR, MAG, ZDIR, Z and LATCH first"); return; }
      if (pressed(TOP) && pressed(BOTTOM)) { fault("Both Z endpoints are pressed"); return; }
      digitalWrite(STEP, LOW);
      held = 0;
      heldKnown = true;
      returnPocket = -1;
      clearMap();
      mode = AUTO;
      Out.println("AUTO armed; run INIT with empty spindle, clear reader and verified crank arc");
    } else {
      Out.println("Use ARM BENCH or ARM AUTO CONFIRM. Release any retained hold before BENCH.");
    }
    return;
  }
  if (argc == 2 && !strcmp(a[0], "RESET") && !strcmp(a[1], "MAP")) {
    if (heldKnown && held) Out.println("Return held tool before clearing map");
    else { clearMap(); Out.println("Map invalidated"); }
    return;
  }

  busy = true;
  if (mode == BENCH) benchCommand(argc, a);
  else if (mode == AUTO) autoCommand(argc, a);
  else Out.println("Motion disarmed. See HELP.");
  busy = false;
}

void serviceNetwork() {
  if (linkLostFlag) {
    linkLostFlag = false;
    if (FAULT_ON_LINK_LOSS && busy) { fault("WiFi controller disconnected during motion"); return; }
    Out.println("WiFi controller disconnected");
  }
  Line l;
  while (inQ && xQueueReceive(inQ, &l, 0) == pdTRUE) dispatch(l.s);
}

void serviceSerial() {
  serviceNetwork();
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (inputOverflow) Out.println("Command too long");
      else if (inputLength) {
        char command[sizeof(inputLine)];
        memcpy(command, inputLine, inputLength);
        command[inputLength] = '\0';
        inputLength = 0;
        // Motion commands call serviceSerial() again while running.
        dispatch(command);
        continue;
      }
      inputOverflow = false;
      inputLength = 0;
    } else if (!inputOverflow) {
      if (inputLength + 1 < sizeof(inputLine)) inputLine[inputLength++] = c;
      else inputOverflow = true;
    }
  }
}

void setup() {
  setZEnabled(false);
  for (uint8_t pin : MAG) {
    digitalWrite(pin, LOW);
    pinMode(pin, OUTPUT);
  }
  digitalWrite(STEP, LOW); pinMode(STEP, OUTPUT);
  digitalWrite(DIR, LOW); pinMode(DIR, OUTPUT);
  digitalWrite(PWM, LOW); pinMode(PWM, OUTPUT);
  for (uint8_t pin : ID) pinMode(pin, INPUT_PULLUP);
  pinMode(TOP, INPUT_PULLUP);
  pinMode(BOTTOM, INPUT_PULLUP);
  pinMode(IR, INPUT);
  Serial.begin(115200);
#if ARDUINO_USB_CDC_ON_BOOT
  Serial.setTxTimeoutMs(0);   // powered-only USB (no terminal open) must not stall motion
#endif
  Out.println("HH4 Glyph C6 | DISARMED | type HELP");
  loadCalibration();
  showCalStatus();
  startNetwork();
}

void loop() {
  serviceSerial();
  static uint32_t overlapSince = 0;
  static bool overlap = false;
  const bool both = mode != DISARMED && pressed(TOP) && pressed(BOTTOM);
  if (both && !overlap) overlapSince = millis();
  overlap = both;
  if (both && millis() - overlapSince >= 15) fault("Both Z endpoints are pressed");
  if (watchInputs) {
    static uint32_t lastAt = 0;
    static int last = -1;
    if (millis() - lastAt >= 50) {
      lastAt = millis();
      int value = (idBits() << 3) | (pressed(TOP) << 2) |
                  (pressed(BOTTOM) << 1) | digitalRead(IR);
      if (value != last) {
        last = value;
        readInputs();
      }
    }
  }
  delay(1);
}
