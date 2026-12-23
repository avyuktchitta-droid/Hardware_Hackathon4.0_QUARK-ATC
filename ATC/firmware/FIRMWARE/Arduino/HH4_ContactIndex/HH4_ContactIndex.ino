/*
 * HH4 PS07 tool changer. Arduino-ESP32 3.x, USB Serial at 115200.
 * Bench and integrated modes share the updated handoff wiring.
 * Power up disarmed. Calibration is held in RAM; see HELP and CONFIG.
 */
#include <Arduino.h>
#include <ctype.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

// GPIO numbers, cross-checked against PCB Cupid's Glyph C6 pinout.
constexpr uint8_t MAG[] = {18, 19, 20, 21};   // D18 D19 D20 SCK
constexpr uint8_t STEP = 22, DIR = 23;        // MO (handoff MD), MI
constexpr uint8_t EN = 7, PWM = 6;            // D7, D6
constexpr uint8_t ID[] = {3, 2, 1};           // A3 A2 A1, MSB first
constexpr uint8_t TOP = 0, BOTTOM = 14;       // A0, D14
// The three tool contacts are the only magazine sensor. No holder = no index.
constexpr uint8_t HALF_STEP[] = {1, 3, 2, 6, 4, 12, 8, 9};
constexpr uint8_t TOOL_FROM_CODE[] = {0, 3, 2, 4, 1, 255, 255, 255};

struct MachineConfig {
  uint32_t magStepUs = 3500;                 // Initial unloaded rate
  uint32_t contactUs = 12000;
  uint16_t pitchMin = 0, pitchMax = 0, widthMin = 0, widthMax = 0;
  uint16_t approach = 0, seekMax = 0;        // Backlash take-up and search bound
  int16_t centerTrim = 0;                   // Half-steps from contact midpoint
  int zUpLevel = -1;
  uint32_t zStepUs = 4000;
  uint16_t zMin = 0, zMax = 0, zHomeMax = 0, zReleaseMax = 0;
  uint16_t openUs = 0, closeUs = 0, latchSettleMs = 0;
};
MachineConfig cfg;
enum Mode { DISARMED, BENCH, AUTO };
Mode mode = DISARMED;
bool busy = false, faulted = false, mapValid = false;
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
bool contact() { return idBits() != 0; }
bool topClear() { return pressed(TOP) && !pressed(BOTTOM); }

void setZEnabled(bool on) {
  if (on) {
    digitalWrite(EN, LOW);
    pinMode(EN, OUTPUT_OPEN_DRAIN);
    digitalWrite(EN, LOW);
  } else {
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
  Serial.printf("FAULT %s | Z hold=%d | latch command=%u us\n",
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

// Confirm presence separately from identity: T4 may initially touch just one switch.
bool stableContact(bool &value) {
  value = contact();
  for (int i=0; i<4; ++i) {
    if (!pauseUs(cfg.contactUs / 4)) return false;
    if (contact() != value) return fault("Unstable holder contact");
  }
  return true;
}

bool magazineStep(int direction) {
  if (!topClear()) return fault("Z_TOP required during carousel movement");
  phaseIndex = (phaseIndex + (direction > 0 ? 1 : 7)) & 7;
  uint8_t mask = HALF_STEP[phaseIndex];
  for (int i = 0; i < 4; ++i) digitalWrite(MAG[i], (mask >> i) & 1);
  magSteps += direction;
  return pauseUs(cfg.magStepUs);
}

bool seekContact(bool desired, uint16_t maxSteps, int32_t &edge) {
  // Stop stepping briefly at a candidate edge and confirm it at rest.
  for (uint16_t i = 0; i < maxSteps; ++i) {
    if (!magazineStep(1)) return false;
    if (contact() != desired) continue;
    if (!pauseUs(cfg.contactUs)) return false;
    if (contact() != desired) return fault("Contact bounced at edge");
    {
      edge = magSteps;
      return true;
    }
  }
  return fault(desired ? "No holder in search window" : "Contact did not release");
}

bool advanceIndex(bool first, uint16_t &pitch) {
  bool active;
  if (!stableContact(active)) return false;
  if (!first && !active) return fault("Carousel left the indexed holder");
  int32_t leading = 0, trailing = 0, ignored = 0;
  if (active && !seekContact(false, cfg.widthMax + cfg.approach, ignored)) return false;
  if (!seekContact(true, first ? cfg.seekMax : cfg.pitchMax, leading)) return false;
  if (!first) {
    int32_t interval = leading - lastLeading;
    if (interval < cfg.pitchMin || interval > cfg.pitchMax)
      return fault("Holder pitch outside calibrated window");
    pitch = interval;
  }
  if (!seekContact(false, cfg.widthMax, trailing)) return false;
  const int32_t width = trailing - leading;
  if (width < cfg.widthMin || width > cfg.widthMax)
    return fault("Contact width outside calibrated window");
  const int32_t offset = width / 2 + cfg.centerTrim;
  if (offset <= 0 || offset >= width) return fault("Trim outside contact window");

  // Overshoot in reverse and finish forward to take up drivetrain play.
  for (int32_t i = 0; i < width - offset + cfg.approach; ++i)
    if (!magazineStep(-1)) return false;
  for (uint16_t i = 0; i < cfg.approach; ++i)
    if (!magazineStep(1)) return false;
  if (!pauseUs(80000) || !stableContact(active)) return false;
  if (!active || !topClear()) return fault("Contact or TOP lost at centre");
  lastLeading = leading;
  return true;
}

bool zMove(bool up, uint16_t maximum, uint16_t minimum, bool seekEndpoint) {
  const uint8_t target = up ? TOP : BOTTOM;
  const uint8_t origin = up ? BOTTOM : TOP;
  if (pressed(TOP) && pressed(BOTTOM)) return fault("Both Z endpoints are pressed");
  if (pressed(target)) {
    if (!pauseUs(15000)) return false;
    if (pressed(target) && !pressed(origin)) {
      if (seekEndpoint && minimum == 0) { setZEnabled(true); return true; }
      Serial.println("Z already at requested endpoint");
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
        Serial.printf("Z endpoint after %u pulses\n", count);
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
  Serial.printf("Z jog completed %u pulses\n", maximum);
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
  Serial.printf("Latch commanded %u us\n", pulse);
  return pauseUs(uint32_t(cfg.latchSettleMs ? cfg.latchSettleMs : 350) * 1000);
}

bool verifyTool(uint8_t expected, const char *message) {
  uint8_t actual;
  if (!stableId(actual)) return false;
  if (actual == expected) return true;
  Serial.printf("Expected tool=%u, sensed=%u (0 means empty)\n", expected, actual);
  return fault(message);
}

bool scanInventory() {
  if (!zEnabled || !topClear()) return fault("Home first. Scan requires Z_TOP active and Z_BOTTOM released");
  clearMap();
  magSteps = 0;
  uint16_t pitch = 0;
  if (!advanceIndex(true, pitch)) return false;
  int32_t firstLeading = lastLeading;
  uint8_t seen = 0;
  for (int i = 0; i < 4; ++i) {
    uint8_t tool;
    if (!stableId(tool)) return false;
    if (!tool) return fault("All four holders required");
    if (seen & (1 << tool)) return fault("Duplicate tool in inventory");
    seen |= 1 << tool;
    inventory[i] = tool;
    Serial.printf("Scanned P%d tool=%u\n", i + 1, tool);
    if (!advanceIndex(false, pitch)) return false;
  }
  const int32_t turn = lastLeading - firstLeading;
  if (turn < 4L * cfg.pitchMin || turn > 4L * cfg.pitchMax)
    return fault("Four-pocket turn outside calibrated window");
  if (!verifyTool(inventory[0], "Wrap scan disagrees with first pocket")) return false;
  pocket = 0;
  mapValid = true;
  Serial.printf("Scan done at P1, four pitches = %ld half-steps\n", (long)turn);
  return true;
}

bool goToPocket(int destination) {
  if (!zEnabled || !topClear()) return fault("Carousel requires held Z_TOP");
  if (!mapValid || pocket < 0 || destination < 0 || destination > 3)
    return fault("Invalid pocket");
  // No position reference exists once a holder has been lifted.
  if (held) {
    if (destination != pocket || pocket != returnPocket)
      return fault("Cannot index with a tool held");
    return verifyTool(0, "Original seat obstructed");
  }
  if (!verifyTool(inventory[pocket], "Start ID changed")) return false;
  while (pocket != destination) {
    uint16_t pitch;
    if (!advanceIndex(false, pitch)) return false;
    pocket = (pocket + 1) % 4;
    if (!verifyTool(inventory[pocket], "Unexpected holder at index")) return false;
  }
  return true;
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
  Serial.printf("HELD T%d | source P%d verified empty\n", tool, source + 1);
  return true;
}

bool returnTool(int destination) {
  if (!goToPocket(destination) || !verifyTool(0, "Destination physically occupied") ||
      !moveStroke(false) || !servoCommand(cfg.openUs) || !moveStroke(true) ||
      !verifyTool(held, "Destination tool ID disagrees after return")) return false;
  inventory[destination] = held;
  Serial.printf("RETURNED T%u to P%d\n", held, destination + 1);
  held = 0;
  returnPocket = -1;
  return true;
}

void readInputs() {
  uint8_t bits = idBits();
  uint8_t tool = TOOL_FROM_CODE[bits];
  Serial.printf("ID=%d%d%d (%s%u) TOP=%d BOTTOM=%d CONTACT=%d\n",
                !!(bits & 4), !!(bits & 2), !!(bits & 1),
                tool == 255 ? "invalid " : tool == 0 ? "clear " : "T", tool,
                pressed(TOP), pressed(BOTTOM), bits != 0);
}

void showStatus() {
  const char *modeName = mode == AUTO ? "AUTO" : mode == BENCH ? "BENCH" : "DISARMED";
  Serial.printf("Mode=%s fault=%d map=%d pocket=%d Zhold=%d latch=%u us held=",
                modeName, faulted, mapValid, pocket + 1, zEnabled, servoUs);
  if (!heldKnown) Serial.println("UNKNOWN");
  else Serial.println(held);
  readInputs();
}

void showConfig() {
  Serial.printf("Contact debounce=%lu us | MAG step=%lu us\n",
                (unsigned long)cfg.contactUs, (unsigned long)cfg.magStepUs);
  Serial.printf("MAG pitch=%u..%u width=%u..%u approach=%u seek=%u trim=%d\n",
                cfg.pitchMin, cfg.pitchMax, cfg.widthMin, cfg.widthMax,
                cfg.approach, cfg.seekMax, cfg.centerTrim);
  Serial.printf("Z up=%d period=%lu us stroke=%u..%u homeMax=%u releaseMax=%u\n",
                cfg.zUpLevel, (unsigned long)cfg.zStepUs, cfg.zMin, cfg.zMax,
                cfg.zHomeMax, cfg.zReleaseMax);
  Serial.printf("LATCH open=%u close=%u settle=%u ms\n",
                cfg.openUs, cfg.closeUs, cfg.latchSettleMs);
}

void help() {
  Serial.println(
    "HELP | PINS | STATUS | READ | WATCH ON/OFF | CONFIG | LIST\n"
    "ARM BENCH | ARM AUTO CONFIRM | DISARM CONFIRM | STOP | RECOVER CONFIRM\n"
    "SET CONTACT_US <4000..50000> | SET MAG_US <us>\n"
    "SET MAG <pitchMin> <pitchMax> <widthMin> <widthMax> <approach> <seekMax> <trim>\n"
    "SET ZDIR HIGH/LOW | SET Z_US <us>\n"
    "SET Z <strokeMin> <strokeMax> <homeMax> <releaseMax>\n"
    "SET LATCH <open_us> <closed_us> <settle_ms>\n"
    "BENCH: MAG JOG/TRACE/FIND FWD/REV <steps> (TOP required) | MAG OFF\n"
    "BENCH: Z JOG UP/DOWN <pulses> | LATCH US <pulse_us> | LATCH OPEN/CLOSE/OFF\n"
    "BENCH: OUT IN1/IN2/IN3/IN4/STEP/DIR 0/1 (drivers disconnected)\n"
    "AUTO: INIT | Z HOME CONFIRM | SCAN | GOTO Pn | RESET MAP\n"
    "AUTO: PICK Tn | RETURN | CHANGE Tn (four holders, same-seat return only)");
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
    Serial.println("Disarm before changing AUTO calibration");
    return;
  }
  if (argc == 3 && !strcmp(a[1], "CONTACT_US")) {
    long us = parseNumber(a[2],4000,50000);
    if (us == LONG_MIN) { Serial.println("Use SET CONTACT_US 4000..50000"); return; }
    cfg.contactUs = us;
  } else if (argc == 3 && !strcmp(a[1], "ZDIR")) {
    int level = !strcmp(a[2], "HIGH") ? HIGH : !strcmp(a[2], "LOW") ? LOW : -1;
    if (level < 0) { Serial.println("Use HIGH or LOW"); return; }
    cfg.zUpLevel = level;
  } else if (argc == 3 && (!strcmp(a[1], "MAG_US") || !strcmp(a[1], "Z_US"))) {
    long interval = parseNumber(a[2], 1500, 20000);
    if (interval == LONG_MIN) { Serial.println("Use 1500..20000 us"); return; }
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
      Serial.println("Invalid MAG calibration values"); return;
    }
    cfg.pitchMin = pMin; cfg.pitchMax = pMax;
    cfg.widthMin = wMin; cfg.widthMax = wMax; cfg.approach = approach;
    cfg.seekMax = seek; cfg.centerTrim = trim;
  } else if (argc == 6 && !strcmp(a[1], "Z")) {
    long minimum = parseNumber(a[2], 1, 10000), maximum = parseNumber(a[3], 1, 10000);
    long home = parseNumber(a[4], 1, 10000), release = parseNumber(a[5], 1, 10000);
    if (minimum == LONG_MIN || maximum == LONG_MIN || home == LONG_MIN ||
        release == LONG_MIN || minimum > maximum || release >= minimum || home > maximum) {
      Serial.println("Invalid Z calibration values"); return;
    }
    cfg.zMin = minimum; cfg.zMax = maximum;
    cfg.zHomeMax = home; cfg.zReleaseMax = release;
  } else if (argc == 5 && !strcmp(a[1], "LATCH")) {
    long open = parseNumber(a[2], 500, 2100), close = parseNumber(a[3], 900, 2100);
    long settle = parseNumber(a[4], 50, 3000);
    if ((open < 900 && !(open == 500 && close == 2000 && settle >= 1000)) || close == LONG_MIN || open == close || settle == LONG_MIN) {
      Serial.println("Invalid LATCH calibration values"); return;
    }
    cfg.openUs = open; cfg.closeUs = close; cfg.latchSettleMs = settle;
  } else {
    Serial.println("Invalid SET syntax; see HELP");
    return;
  }
  showConfig();
}

void benchCommand(int argc, char **a) {
  if (argc == 4 && !strcmp(a[0], "MAG") &&
      (!strcmp(a[1], "JOG") || !strcmp(a[1], "FIND") || !strcmp(a[1], "TRACE"))) {
    int direction = !strcmp(a[2], "FWD") ? 1 : !strcmp(a[2], "REV") ? -1 : 0;
    long steps = parseNumber(a[3], 1, 5500);
    const bool trace = !strcmp(a[1], "TRACE");
    if (!direction || steps == LONG_MIN) {
      Serial.println("Use MAG JOG/TRACE/FIND FWD/REV 1..5500");
      return;
    }
    struct Edge { int step; bool active; };
    Edge edges[24];
    int edgeCount = 0;
    bool previous, overflow = false;
    if (!topClear()) { Serial.println("Blocked: verify TOP=1 BOTTOM=0"); return; }
    if (!stableContact(previous)) return;
    bool find = !strcmp(a[1],"FIND");
    Serial.printf("MAG start CONTACT=%d\n", previous);
    // If already touching a holder, leave it before accepting a new one.
    for (int i = 1; i <= steps; ++i) {
      if (!magazineStep(direction)) return;
      if (find && contact() != previous) {
        if (!stableContact(previous)) return;
        if (previous) {
          stopMagazine();
          if (!pauseUs(80000) || !stableContact(previous)) return;
          if (!previous || !topClear()) { fault("Contact or TOP lost after stop"); return; }
          uint8_t tool;
          if (!stableId(tool)) return;
          if (!tool) { fault("Contact lost"); return; }
          Serial.printf("CONTACT step=%d (edge only, not centred)\n",i);
          readInputs();
          return;
        }
      }
      if (!trace || contact() == previous) continue;
      if (!pauseUs(cfg.contactUs)) return;
      if (contact() != previous) {
        previous = !previous;
        if (edgeCount < 24) edges[edgeCount++] = {i, previous};
        else overflow = true;
      }
    }
    stopMagazine();
    if (find) { Serial.println("No new holder within step limit"); return; }
    for (int i = 0; i < edgeCount; ++i)
      Serial.printf("TRACE %s step=%d\n", edges[i].active ? "LEAD" : "TRAIL", edges[i].step);
    if (overflow) Serial.println("TRACE buffer full; repeat with fewer steps");
    Serial.printf("MAG completed %ld half-steps\n", steps);
  } else if (argc == 2 && !strcmp(a[0], "MAG") && !strcmp(a[1], "OFF")) {
    stopMagazine();
    Serial.println("Magazine coils released");
  } else if (argc == 4 && !strcmp(a[0], "Z") && !strcmp(a[1], "JOG")) {
    bool up = !strcmp(a[2], "UP");
    long steps = parseNumber(a[3], 1, 2500);
    if ((!up && strcmp(a[2], "DOWN")) || steps == LONG_MIN || cfg.zUpLevel < 0) {
      Serial.println("SET ZDIR first; use Z JOG UP/DOWN 1..2500"); return;
    }
    zMove(up, steps, 0, false);
  } else if (argc == 3 && !strcmp(a[0], "LATCH") && !strcmp(a[1], "US")) {
    long pulse = parseNumber(a[2], 900, 2100);
    if (pulse == LONG_MIN) { Serial.println("Use LATCH US 900..2100"); return; }
    servoCommand(pulse);
  } else if (argc == 2 && !strcmp(a[0], "LATCH") &&
             (!strcmp(a[1], "OPEN") || !strcmp(a[1], "CLOSE"))) {
    uint16_t pulse = !strcmp(a[1], "OPEN") ? cfg.openUs : cfg.closeUs;
    if (pulse) servoCommand(pulse);
    else Serial.println("Calibrate with LATCH US, then SET LATCH first");
  } else if (argc == 2 && !strcmp(a[0], "LATCH") && !strcmp(a[1], "OFF")) {
    if (servoAttached) ledcDetach(PWM);
    servoAttached = false;
    servoUs = 0;
    digitalWrite(PWM, LOW);
    pinMode(PWM, OUTPUT);
    Serial.println("Latch PWM off");
  } else if (argc == 3 && !strcmp(a[0], "OUT")) {
    const char *names[] = {"IN1", "IN2", "IN3", "IN4", "STEP", "DIR"};
    const uint8_t pins[] = {MAG[0], MAG[1], MAG[2], MAG[3], STEP, DIR};
    long level = parseNumber(a[2], 0, 1);
    for (size_t i = 0; level != LONG_MIN && i < 6; ++i) {
      if (strcmp(a[1], names[i])) continue;
      digitalWrite(pins[i], level);
      Serial.printf("GPIO%u=%ld\n", pins[i], level);
      return;
    }
    Serial.println("Use OUT IN1/IN2/IN3/IN4/STEP/DIR 0/1");
  } else {
    Serial.println("Unknown BENCH command; see HELP");
  }
}

bool readyForAuto() {
  return cfg.pitchMin && cfg.zUpLevel >= 0 &&
         cfg.zMin && cfg.openUs && cfg.closeUs;
}

void autoCommand(int argc, char **a) {
  if (argc == 3 && !strcmp(a[0], "Z") && !strcmp(a[1], "HOME") &&
      !strcmp(a[2], "CONFIRM")) {
    if (!topClear()) { Serial.println("Verify TOP before home"); return; }
    if (held || !heldKnown) { Serial.println("Home requires a confirmed empty spindle"); return; }
    clearMap();
    if (zMove(true, cfg.zHomeMax, 0, true)) Serial.println("At Z_TOP");
    return;
  }
  if (argc == 1 && (!strcmp(a[0], "INIT") || !strcmp(a[0], "SCAN"))) {
    if (!heldKnown || held) { Serial.println("Scan requires an empty spindle"); return; }
    if (!topClear()) { fault("TOP required before scan"); return; }
    if (!strcmp(a[0], "INIT")) {
      clearMap();
      if (!zMove(true, cfg.zHomeMax, 0, true) || !servoCommand(cfg.openUs)) return;
    }
    scanInventory();
    return;
  }
  if (!mapValid || !heldKnown) {
    Serial.println("Run INIT or SCAN with an empty spindle first"); return;
  }
  if (!strcmp(a[0], "GOTO") && argc == 2) {
    int p = numberTag(a[1], 'P');
    if (p < 0) { Serial.println("Use GOTO P1..P4"); return; }
    if (held) { Serial.println("RETURN first"); return; }
    if (goToPocket(p - 1)) Serial.printf("At P%d\n", p);
  } else if (!strcmp(a[0], "RETURN") && (argc == 1 || argc == 2)) {
    int p = argc == 1 ? returnPocket : numberTag(a[1], 'P') - 1;
    if (!held || p < 0 || p != returnPocket || inventory[p] != 0) {
      Serial.println("RETURN requires held tool and original seat"); return;
    }
    returnTool(p);
  } else if ((!strcmp(a[0], "PICK") && argc == 2) ||
             (!strcmp(a[0], "CHANGE") && argc == 2)) {
    int tool = numberTag(a[1], 'T');
    bool change = !strcmp(a[0], "CHANGE");
    if (tool < 0) { Serial.println("Use T1..T4"); return; }
    if (change && tool == held) { Serial.println("Requested tool already held"); return; }
    if (toolPocket(tool) < 0) { Serial.println("Requested tool absent from map"); return; }
    if (held) {
      if (!change || returnPocket < 0 || inventory[returnPocket] != 0) {
        Serial.println("Held tool must be returned to an empty pocket first"); return;
      }
      if (!returnTool(returnPocket)) return;
    }
    pickTool(tool);
  } else if (!strcmp(a[0],"TRANSFER")) {
    Serial.println("TRANSFER unavailable: no empty-pocket reference");
  } else {
    Serial.println("Unknown AUTO command; see HELP");
  }
}

void dispatch(char *line) {
  char *a[12];
  int argc = 0;
  char *cursor = nullptr;
  for (char *token = strtok_r(line, " \t", &cursor); token;
       token = strtok_r(nullptr, " \t", &cursor)) {
    if (argc == 12) { Serial.println("Too many arguments"); return; }
    for (char *c = token; *c; ++c) *c = toupper(static_cast<unsigned char>(*c));
    a[argc++] = token;
  }
  if (!argc) return;
  if (argc == 1 && !strcmp(a[0], "STOP")) { fault("Serial STOP"); return; }
  if (busy) { Serial.println("BUSY; STOP is available"); return; }

  if (argc == 1 && !strcmp(a[0], "HELP")) { help(); return; }
  if (argc == 1 && !strcmp(a[0], "PINS")) {
    Serial.println("MAG IN1..4 = D18/18 D19/19 D20/20 SCK/21");
    Serial.println("A4988 STEP=MO/22 DIR=MI/23 EN=D7/7 (active LOW)");
    Serial.println("Servo=D6/6 ID[MSB..LSB]=A3/3 A2/2 A1/1");
    Serial.println("Z_TOP=A0/0 Z_BOTTOM=D14/14 INDEX=ID contacts");
    return;
  }
  if (argc == 1 && !strcmp(a[0], "STATUS")) { showStatus(); return; }
  if (argc == 1 && !strcmp(a[0], "READ")) { readInputs(); return; }
  if (argc == 1 && !strcmp(a[0], "CONFIG")) { showConfig(); return; }
  if (argc == 1 && !strcmp(a[0], "LIST")) {
    if (!mapValid) Serial.println("Inventory invalid; scan required");
    else for (int i = 0; i < 4; ++i) {
      if (inventory[i]) Serial.printf("P%d: T%u\n", i + 1, inventory[i]);
      else Serial.printf("P%d: EMPTY\n", i + 1);
    }
    return;
  }
  if (argc == 2 && !strcmp(a[0], "WATCH")) {
    if (!strcmp(a[1], "ON")) { watchInputs = true; readInputs(); }
    else if (!strcmp(a[1], "OFF")) watchInputs = false;
    else Serial.println("Use WATCH ON or WATCH OFF");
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
    Serial.println("DISARMED; Z hold released; latch command retained");
    return;
  }
  if (argc == 2 && !strcmp(a[0], "RECOVER") && !strcmp(a[1], "CONFIRM")) {
    // No movement on recovery. Retain Z hold and latch output if active.
    faulted = false;
    mode = DISARMED;
    heldKnown = false;
    clearMap();
    Serial.println("Fault cleared, disarmed. Inspect the mechanism before ARM.");
    return;
  }
  if (faulted) { Serial.println("FAULT; inspect hardware, then RECOVER CONFIRM"); return; }
  if (!strcmp(a[0], "SET")) { configCommand(argc, a); return; }
  if (!strcmp(a[0], "ARM")) {
    if (mode != DISARMED) { Serial.println("Disarm before switching modes"); return; }
    if (argc == 2 && !strcmp(a[1], "BENCH") && !zEnabled) {
      mode = BENCH;
      Serial.println("BENCH armed; use isolated, unloaded mechanisms");
    } else if (argc == 3 && !strcmp(a[1], "AUTO") && !strcmp(a[2], "CONFIRM")) {
      if (!topClear()) { Serial.println("Verify TOP=1 BOTTOM=0 before AUTO"); return; }
      if (!readyForAuto()) { Serial.println("Calibrate MAG, ZDIR, Z and LATCH first"); return; }
      if (pressed(TOP) && pressed(BOTTOM)) { fault("Both Z endpoints are pressed"); return; }
      digitalWrite(STEP, LOW);
      held = 0;
      heldKnown = true;
      returnPocket = -1;
      clearMap();
      mode = AUTO;
      Serial.println("AUTO armed; run INIT with empty spindle, clear reader and verified crank arc");
    } else {
      Serial.println("Use ARM BENCH or ARM AUTO CONFIRM. Release any retained hold before BENCH.");
    }
    return;
  }
  if (argc == 2 && !strcmp(a[0], "RESET") && !strcmp(a[1], "MAP")) {
    if (heldKnown && held) Serial.println("Return held tool before clearing map");
    else { clearMap(); Serial.println("Map invalidated"); }
    return;
  }

  busy = true;
  if (mode == BENCH) benchCommand(argc, a);
  else if (mode == AUTO) autoCommand(argc, a);
  else Serial.println("Motion disarmed. See HELP.");
  busy = false;
}

void serviceSerial() {
  while (Serial.available()) {
    char c = Serial.read();
    if (c == '\r' || c == '\n') {
      if (inputOverflow) Serial.println("Command too long");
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
  Serial.begin(115200);
  Serial.println("HH4 Glyph C6 CONTACT INDEX | DISARMED | type HELP");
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
                  (pressed(BOTTOM) << 1);
      if (value != last) {
        last = value;
        readInputs();
      }
    }
  }
  delay(1);
}
