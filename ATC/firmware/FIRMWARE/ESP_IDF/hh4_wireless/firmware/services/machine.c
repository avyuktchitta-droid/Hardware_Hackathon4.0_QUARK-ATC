/** @file machine.c
 * @brief HH4 command policy and cancellable motion sequences migrated from the supplied sketch.
 * Only the controller task accesses this module's RAM state.
 */
#include "machine.h"
#include "machine_port.h"
#include "app_config.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum { DISARMED, BENCH, AUTO } machine_mode_t;
typedef struct {
    int ir_level, up_level;
    uint32_t mag_us, ir_us, z_us;
    long pitch_min, pitch_max, width_min, width_max, approach, seek, trim;
    long z_min, z_max, home, release, open, close, settle;
} calibration_t;
static calibration_t cfg;
static machine_snapshot_t state;
static bool watch;
static unsigned phase;
static int return_pocket;
static int64_t last_leading;
static uint64_t last_watch;
static int last_inputs;
static const uint8_t phases[] = {1,3,2,6,4,12,8,9};
static const uint8_t tool_codes[] = {0,3,2,4,1,255,255,255};

/* Inputs use the supplied active-low switch interpretation. */
static bool pressed(machine_signal_t signal) { return machine_port_read(signal) == 0; }
static bool top_clear(void) { return pressed(MACHINE_TOP) && !pressed(MACHINE_BOTTOM); }
static bool ir_active(void) { return cfg.ir_level >= 0 && machine_port_read(MACHINE_IR) == cfg.ir_level; }
static unsigned id_bits(void)
{
    return ((unsigned)pressed(MACHINE_ID_MSB) << 2U) |
           ((unsigned)pressed(MACHINE_ID_MID) << 1U) | (unsigned)pressed(MACHINE_ID_LSB);
}
/* A failed or interrupted move invalidates every inferred pocket location. */
static void clear_map(void)
{
    state.map_valid = false; state.pocket = -1;
    memset(state.inventory, 0, sizeof(state.inventory));
}
static bool fault(const char *reason);
/* Every GPIO error enters the same retained-hold fault policy. */
static bool output(machine_signal_t signal, int level)
{
    if (!machine_port_write(signal, level)) { return fault("GPIO_WRITE_FAILED"); }
    return true;
}
/* Attempt every coil release even if one GPIO operation fails. */
static bool release_magazine(void)
{
    bool ok = true;
    for (int i = MACHINE_MAG1; i <= MACHINE_MAG4; ++i) {
        if (!machine_port_write((machine_signal_t)i, 0)) { ok = false; }
    }
    return ok;
}
static bool enable_z(bool enabled)
{
    if (!machine_port_enable(enabled)) { return fault("Z_ENABLE_FAILED"); }
    state.z_hold_commanded = enabled; return true;
}
/* Fault entry never intentionally releases an AUTO load or its latch. */
static bool fault(const char *reason)
{
    if (state.faulted) { return false; }
    state.faulted = true;
    bool stopped = machine_port_write(MACHINE_STEP, 0);
    if (!release_magazine()) { stopped = false; }
    if (state.mode != AUTO) {
        if (machine_port_enable(false)) { state.z_hold_commanded = false; }
        else { stopped = false; }
    }
    clear_map(); state.held_known = false;
    (void)snprintf(state.fault_reason, sizeof(state.fault_reason), "%s", reason);
    machine_port_cancel_consumed();
    machine_port_print("FAULT %s | stop_outputs_ok=%d Z_hold_commanded=%d latch_command_us=%u\n",
                       reason, stopped, state.z_hold_commanded, state.latch_command_us);
    return false;
}
static void read_inputs(void)
{
    unsigned bits = id_bits();
    machine_port_print("ID=%u%u%u tool=%u TOP=%d BOTTOM=%d IR_raw=%d IR_active=%d (-1 unset)\n",
        (bits >> 2U)&1U, (bits >> 1U)&1U, bits&1U, tool_codes[bits],
        pressed(MACHINE_TOP), pressed(MACHINE_BOTTOM), machine_port_read(MACHINE_IR),
        cfg.ir_level < 0 ? -1 : (int)ir_active());
}
void machine_poll(void)
{
    const char *reason = machine_port_cancel_reason();
    if (reason != NULL) {
        if (!state.faulted) { (void)fault(reason); }
        else { machine_port_cancel_consumed(); }
    }
    state.uptime_us = machine_port_now_us();
    state.inputs = (uint8_t)((id_bits()<<3U) | ((unsigned)pressed(MACHINE_TOP)<<2U) |
                   ((unsigned)pressed(MACHINE_BOTTOM)<<1U) | (unsigned)machine_port_read(MACHINE_IR));
    if (watch && state.uptime_us - last_watch >= APP_WATCH_PERIOD_US) {
        last_watch = state.uptime_us;
        if (last_inputs != state.inputs) { last_inputs = state.inputs; read_inputs(); }
    }
    machine_port_publish(&state);
}
/* Short one-shot waits yield the CPU and keep cancellation independent of serial TX. */
static bool pause_us(uint32_t interval_us)
{
    uint64_t start = machine_port_now_us();
    do {
        machine_poll();
        if (state.faulted) { return false; }
        uint64_t elapsed = machine_port_now_us() - start;
        if (elapsed >= interval_us) { return true; }
        uint32_t remaining = (uint32_t)((uint64_t)interval_us - elapsed);
        uint32_t slice = remaining > APP_WAIT_SLICE_US ? APP_WAIT_SLICE_US : remaining;
        if (!machine_port_wait(slice, false)) {
            const char *reason = machine_port_cancel_reason();
            return fault(reason != NULL ? reason : "WAIT_TIMER_FAILED");
        }
    } while (true);
}
static bool stable_id(uint8_t *tool)
{
    unsigned bits = id_bits();
    for (unsigned sample = 1; sample < APP_ID_SAMPLES; ++sample) {
        if (!pause_us(APP_ID_SAMPLE_US)) { return false; }
        if (id_bits() != bits) { return fault("TOOL_ID_UNSTABLE"); }
    }
    *tool = tool_codes[bits];
    return *tool != 255U || fault("TOOL_ID_INVALID");
}
static bool stable_ir(bool *active)
{
    *active = ir_active();
    for (unsigned attempt = 0; attempt < APP_IR_ATTEMPTS; ++attempt) {
        if (!pause_us(cfg.ir_us)) { return false; }
        bool next = ir_active();
        if (next == *active) { return true; }
        *active = next;
    }
    return fault("IR_UNSTABLE");
}
static bool magazine_step(int direction)
{
    machine_poll();
    if (state.faulted) { return false; }
    if (state.mode == AUTO && !top_clear()) { return fault("CAROUSEL_REQUIRES_Z_TOP"); }
    phase = (phase + (direction > 0 ? 1U : 7U)) & 7U;
    for (unsigned i = 0; i < 4U; ++i) {
        if (!output((machine_signal_t)i, (phases[phase] >> i)&1U)) { return false; }
    }
    state.magazine_half_steps += direction;
    return pause_us(cfg.mag_us);
}
static bool seek_ir(bool desired, long maximum, int64_t *edge)
{
    for (long i = 0; i < maximum; ++i) {
        if (!magazine_step(1)) { return false; }
        if (ir_active() != desired) { continue; }
        if (!pause_us(cfg.ir_us)) { return false; }
        if (ir_active() == desired) { *edge = state.magazine_half_steps; return true; }
    }
    return fault(desired ? "IR_OPENING_NOT_FOUND" : "IR_OPENING_DID_NOT_END");
}
/* Center with a reverse overshoot then forward backlash take-up, as in the reference. */
static bool advance_index(bool first)
{
    bool active;
    int64_t leading = 0, trailing = 0, ignored = 0;
    if (!stable_ir(&active)) { return false; }
    if (!first && !active) { return fault("LEFT_INDEX_OPENING"); }
    if (active && !seek_ir(false, cfg.width_max + cfg.approach, &ignored)) { return false; }
    if (!seek_ir(true, first ? cfg.seek : cfg.pitch_max, &leading)) { return false; }
    int64_t pitch = leading - last_leading;
    if (!first && (pitch < cfg.pitch_min || pitch > cfg.pitch_max)) { return fault("IR_PITCH_OUT_OF_RANGE"); }
    if (!seek_ir(false, cfg.width_max, &trailing)) { return false; }
    int64_t width = trailing - leading;
    if (width < cfg.width_min || width > cfg.width_max) { return fault("IR_WIDTH_OUT_OF_RANGE"); }
    int64_t offset = width / 2 + cfg.trim;
    if (offset <= 0 || offset >= width) { return fault("IR_TRIM_OUTSIDE_OPENING"); }
    for (int64_t i = 0; i < width - offset + cfg.approach; ++i) {
        if (!magazine_step(-1)) { return false; }
    }
    for (long i = 0; i < cfg.approach; ++i) { if (!magazine_step(1)) { return false; } }
    if (!stable_ir(&active)) { return false; }
    if (!active) { return fault("IR_INACTIVE_AFTER_CENTER"); }
    last_leading = leading;
    return pause_us(APP_CENTER_SETTLE_US);
}
/* Stop on raw target edges, then debounce at rest without extra pulses. */
static bool z_move(bool up, long maximum, long minimum, bool endpoint)
{
    machine_signal_t target = up ? MACHINE_TOP : MACHINE_BOTTOM;
    machine_signal_t origin = up ? MACHINE_BOTTOM : MACHINE_TOP;
    if (pressed(MACHINE_TOP) && pressed(MACHINE_BOTTOM)) { return fault("Z_ENDPOINT_OVERLAP"); }
    if (pressed(target)) {
        if (!pause_us(APP_ENDPOINT_DEBOUNCE_US)) { return false; }
        if (pressed(target) && !pressed(origin)) {
            if (endpoint && minimum != 0) { return fault("Z_DESTINATION_ALREADY_PRESSED"); }
            return true;
        }
    }
    bool released = !pressed(origin), last_origin = !released;
    uint64_t transition = machine_port_now_us();
    if (!output(MACHINE_STEP, 0) || !output(MACHINE_DIR, up ? cfg.up_level : !cfg.up_level) || !enable_z(true)) { return false; }
    if (!pause_us(APP_DIRECTION_SETUP_US)) { return false; }
    uint64_t start = machine_port_now_us();
    for (long count = 0; ; ++count) {
        machine_poll();
        if (state.faulted) { return false; }
        if (machine_port_now_us()-start > APP_Z_TIMEOUT_US) { return fault("Z_TIMEOUT"); }
        if (pressed(MACHINE_TOP) && pressed(MACHINE_BOTTOM)) { return fault("Z_ENDPOINT_OVERLAP"); }
        if (pressed(target)) {
            if (!pause_us(APP_ENDPOINT_DEBOUNCE_US)) { return false; }
            if (pressed(target)) {
                if (pressed(origin)) { return fault("Z_ENDPOINT_OVERLAP"); }
                if (endpoint && count < minimum) { return fault("Z_ENDPOINT_EARLY"); }
                if (state.mode == BENCH && !enable_z(false)) { return false; }
                machine_port_print("Z endpoint after %ld commanded pulses\n", count); return true;
            }
        }
        bool now_origin = pressed(origin);
        if (now_origin != last_origin) { transition = machine_port_now_us(); }
        last_origin = now_origin;
        if (machine_port_now_us()-transition >= APP_ORIGIN_DEBOUNCE_US) {
            if (!now_origin) { released = true; }
            else if (endpoint && released) { return fault("Z_ORIGIN_REASSERTED"); }
        }
        if (endpoint && now_origin && !released && count >= cfg.release) { return fault("Z_ORIGIN_NOT_RELEASED"); }
        if (count == maximum) { break; }
        if (!machine_port_wait(APP_STEP_HIGH_US, true)) {
            const char *reason = machine_port_cancel_reason();
            return fault(reason != NULL ? reason : "STEP_TIMER_FAILED");
        }
        ++state.z_pulses;
        if (!pause_us(cfg.z_us)) { return false; }
    }
    if (endpoint) { return fault("Z_ENDPOINT_MISSED"); }
    if (!enable_z(false)) { return false; }
    machine_port_print("Z jog completed %ld commanded pulses\n", maximum); return true;
}
static bool latch(uint16_t pulse)
{
    machine_poll();
    if (state.faulted) { return false; }
    if (!machine_port_latch(pulse)) { return fault("LATCH_PWM_FAILED"); }
    state.latch_command_us = pulse;
    machine_port_print("Latch commanded %u us\n", pulse);
    uint32_t settle = cfg.settle != 0 ? (uint32_t)cfg.settle : APP_LATCH_DEFAULT_SETTLE_MS;
    return pause_us(settle * 1000U);
}
static bool verify_tool(unsigned expected, const char *reason)
{
    uint8_t actual;
    if (!stable_id(&actual)) { return false; }
    if (actual != expected) {
        machine_port_print("Expected tool=%u sensed=%u\n", expected, actual);
        return fault(reason);
    }
    return true;
}
static bool scan(void)
{
    if (!top_clear()) { return fault("SCAN_REQUIRES_Z_TOP"); }
    clear_map(); state.magazine_half_steps = 0;
    if (!advance_index(true)) { return false; }
    int64_t first = last_leading;
    unsigned seen = 0;
    for (unsigned i = 0; i < 4U; ++i) {
        uint8_t tool;
        if (!stable_id(&tool)) { return false; }
        if (tool != 0U && (seen & (1U << tool)) != 0U) { return fault("DUPLICATE_TOOL"); }
        seen |= 1U << tool; state.inventory[i] = tool;
        machine_port_print("Scanned P%u tool=%u\n", i+1U, tool);
        if (!advance_index(false)) { return false; }
    }
    int64_t turn = last_leading - first;
    if (turn < 4*cfg.pitch_min || turn > 4*cfg.pitch_max) { return fault("FOUR_PITCH_TURN_INVALID"); }
    if (!verify_tool(state.inventory[0], "WRAP_SCAN_DISAGREES")) { return false; }
    state.pocket = 0; state.map_valid = true;
    machine_port_print("Scan done at P1; half_steps=%lld\n", (long long)turn); return true;
}
static bool go_to(int destination)
{
    if (destination < 0 || destination >= 4 || !state.map_valid) { return fault("POCKET_INVALID"); }
    if (!top_clear()) { return fault("CAROUSEL_REQUIRES_Z_TOP"); }
    for (unsigned moves = 0; state.pocket != destination && moves < 4U; ++moves) {
        if (!advance_index(false)) { return false; }
        state.pocket = (state.pocket+1)%4;
    }
    bool active;
    if (!stable_ir(&active)) { return false; }
    return active || fault("IR_INACTIVE_AT_POCKET");
}
static bool stroke(bool up)
{
    if (!(up ? pressed(MACHINE_BOTTOM) && !pressed(MACHINE_TOP) : top_clear())) { return fault("STROKE_ORIGIN_INVALID"); }
    return z_move(up, cfg.z_max, cfg.z_min, true);
}
static int tool_pocket(int tool)
{
    for (int i = 0; i < 4; ++i) { if (state.inventory[i] == tool) { return i; } }
    return -1;
}
static bool pick(int tool)
{
    int source = tool_pocket(tool);
    if (source < 0) { return fault("TOOL_NOT_IN_MAP"); }
    if (!go_to(source) || !verify_tool((unsigned)tool,"WRONG_SOURCE_TOOL") ||
        !latch((uint16_t)cfg.open) || !stroke(false) || !latch((uint16_t)cfg.close) ||
        !stroke(true) || !verify_tool(0,"SOURCE_NOT_EMPTY")) { return false; }
    state.inventory[source] = 0; state.held_known = true; state.held = tool; return_pocket = source;
    machine_port_print("HELD T%d; source P%d verified empty\n",tool,source+1); return true;
}
static bool return_tool(int destination)
{
    if (!go_to(destination) || !verify_tool(0,"DESTINATION_OCCUPIED") || !stroke(false) ||
        !latch((uint16_t)cfg.open) || !stroke(true) || !verify_tool((unsigned)state.held,"RETURN_ID_DISAGREES")) { return false; }
    state.inventory[destination] = (uint8_t)state.held;
    machine_port_print("RETURNED T%d to P%d\n", state.held,destination+1);
    state.held = 0; return_pocket = -1; return true;
}
/* strtol overflow must not masquerade as a bounded valid calibration. */
static long number(const char *text, long minimum, long maximum)
{
    if (text == NULL || *text == '\0') { return LONG_MIN; }
    errno = 0; char *end = NULL; long value = strtol(text,&end,10);
    if (errno == ERANGE || *end != '\0' || value < minimum || value > maximum) { return LONG_MIN; }
    return value;
}
static int tag(const char *text, char prefix)
{
    if (text == NULL || text[0] != prefix || text[1] < '1' || text[1] > '4' || text[2] != '\0') { return -1; }
    return text[1]-'1';
}
static void show_config(void)
{
    machine_port_print("IR=%d debounce_us=%lu MAG_us=%lu\nMAG pitch=%ld..%ld width=%ld..%ld approach=%ld seek=%ld trim=%ld\nZDIR=%d Z_us=%lu stroke=%ld..%ld home=%ld release=%ld\nLATCH open=%ld close=%ld settle_ms=%ld RAM_ONLY\n",
        cfg.ir_level,(unsigned long)cfg.ir_us,(unsigned long)cfg.mag_us,cfg.pitch_min,cfg.pitch_max,
        cfg.width_min,cfg.width_max,cfg.approach,cfg.seek,cfg.trim,cfg.up_level,(unsigned long)cfg.z_us,
        cfg.z_min,cfg.z_max,cfg.home,cfg.release,cfg.open,cfg.close,cfg.settle);
}
/* Commit calibration only after validating the entire command. */
static void configure(int argc, char **a)
{
    if (state.mode == AUTO) { machine_port_print("Disarm before changing AUTO calibration\n"); return; }
    calibration_t next = cfg;
    if ((argc == 3 || argc == 4) && strcmp(a[1],"IR") == 0) {
        int level = strcmp(a[2],"HIGH") == 0 ? 1 : strcmp(a[2],"LOW") == 0 ? 0 : -1;
        long debounce = argc == 4 ? number(a[3],100,20000) : (long)cfg.ir_us;
        if (level < 0 || debounce == LONG_MIN) { goto invalid; }
        next.ir_level = level; next.ir_us = (uint32_t)debounce;
    } else if (argc == 3 && strcmp(a[1],"ZDIR") == 0) {
        next.up_level = strcmp(a[2],"HIGH") == 0 ? 1 : strcmp(a[2],"LOW") == 0 ? 0 : -1;
        if (next.up_level < 0) { goto invalid; }
    } else if (argc == 3 && (strcmp(a[1],"MAG_US") == 0 || strcmp(a[1],"Z_US") == 0)) {
        long interval = number(a[2],1500,20000);
        if (interval == LONG_MIN) { goto invalid; }
        if (strcmp(a[1],"MAG_US") == 0) { next.mag_us = (uint32_t)interval; }
        else { next.z_us = (uint32_t)interval; }
    } else if (argc == 9 && strcmp(a[1],"MAG") == 0) {
        next.pitch_min=number(a[2],20,6000); next.pitch_max=number(a[3],20,6000);
        next.width_min=number(a[4],4,3000); next.width_max=number(a[5],4,3000);
        next.approach=number(a[6],1,400); next.seek=number(a[7],20,6000); next.trim=number(a[8],-1000,1000);
        if (next.pitch_min==LONG_MIN || next.pitch_max==LONG_MIN || next.width_min==LONG_MIN ||
            next.width_max==LONG_MIN || next.approach==LONG_MIN || next.seek==LONG_MIN || next.trim==LONG_MIN) { goto invalid; }
        if (next.pitch_min>next.pitch_max || next.width_min>next.width_max ||
            next.width_max+next.approach>=next.pitch_min || next.seek<next.pitch_max || labs(next.trim)>=next.width_min/2) { goto invalid; }
    } else if (argc == 6 && strcmp(a[1],"Z") == 0) {
        next.z_min=number(a[2],1,10000); next.z_max=number(a[3],1,10000);
        next.home=number(a[4],1,10000); next.release=number(a[5],1,10000);
        if (next.z_min==LONG_MIN || next.z_max==LONG_MIN || next.home==LONG_MIN || next.release==LONG_MIN ||
            next.z_min>next.z_max || next.release>=next.z_min || next.home>next.z_max) { goto invalid; }
    } else if (argc == 5 && strcmp(a[1],"LATCH") == 0) {
        next.open=number(a[2],900,2100); next.close=number(a[3],900,2100); next.settle=number(a[4],50,3000);
        if (next.open==LONG_MIN || next.close==LONG_MIN || next.open==next.close || next.settle==LONG_MIN) { goto invalid; }
    } else { goto invalid; }
    cfg=next; show_config(); return;
invalid:
    machine_port_print("Invalid SET syntax or calibration range; CONFIG unchanged\n");
}
static void bench(int argc, char **a)
{
    if (argc == 4 && strcmp(a[0],"MAG") == 0 && (strcmp(a[1],"JOG") == 0 || strcmp(a[1],"TRACE") == 0)) {
        int direction=strcmp(a[2],"FWD")==0 ? 1 : strcmp(a[2],"REV")==0 ? -1 : 0;
        long steps=number(a[3],1,5500); bool trace=strcmp(a[1],"TRACE")==0;
        if (direction==0 || steps==LONG_MIN || (trace && cfg.ir_level<0)) { goto invalid; }
        struct { long step; bool active; } edges[APP_TRACE_CAPACITY];
        unsigned count=0; bool previous=ir_active(), overflow=false;
        for (long i=1; i<=steps; ++i) {
            if (!magazine_step(direction)) { return; }
            if (!trace || ir_active()==previous) { continue; }
            if (!pause_us(cfg.ir_us)) { return; }
            if (ir_active()!=previous) {
                previous=!previous;
                if (count<APP_TRACE_CAPACITY) { edges[count].step=i; edges[count].active=previous; ++count; }
                else { overflow=true; }
            }
        }
        if (!release_magazine()) { (void)fault("MAG_RELEASE_FAILED"); return; }
        for (unsigned i=0;i<count;++i) { machine_port_print("TRACE %s step=%ld\n",edges[i].active?"LEAD":"TRAIL",edges[i].step); }
        machine_port_print("MAG completed %ld half-steps; trace_overflow=%d\n",steps,overflow);
    } else if (argc==2 && strcmp(a[0],"MAG")==0 && strcmp(a[1],"OFF")==0) {
        if (!release_magazine()) { (void)fault("MAG_RELEASE_FAILED"); }
    } else if (argc==4 && strcmp(a[0],"Z")==0 && strcmp(a[1],"JOG")==0) {
        bool up=strcmp(a[2],"UP")==0; long steps=number(a[3],1,2500);
        if ((!up && strcmp(a[2],"DOWN")!=0) || steps==LONG_MIN || cfg.up_level<0) { goto invalid; }
        (void)z_move(up,steps,0,false);
    } else if (argc==3 && strcmp(a[0],"LATCH")==0 && strcmp(a[1],"US")==0) {
        long pulse=number(a[2],900,2100); if (pulse==LONG_MIN) { goto invalid; }
        (void)latch((uint16_t)pulse);
    } else if (argc==2 && strcmp(a[0],"LATCH")==0) {
        if (strcmp(a[1],"OFF")==0) {
            if (!machine_port_latch(0)) { (void)fault("LATCH_STOP_FAILED"); }
            else { state.latch_command_us=0; }
        } else {
            long pulse=strcmp(a[1],"OPEN")==0 ? cfg.open : strcmp(a[1],"CLOSE")==0 ? cfg.close : 0;
            if (pulse==0) { goto invalid; } (void)latch((uint16_t)pulse);
        }
    } else if (argc==3 && strcmp(a[0],"OUT")==0) {
        const char *names[]={"IN1","IN2","IN3","IN4","STEP","DIR"};
        long level=number(a[2],0,1); if (level==LONG_MIN) { goto invalid; }
        for (unsigned i=0;i<6U;++i) {
            if (strcmp(a[1],names[i])==0) { (void)output((machine_signal_t)i,(int)level); return; }
        }
        goto invalid;
    } else { goto invalid; }
    return;
invalid:
    machine_port_print("Invalid BENCH command or unset calibration; see HELP\n");
}
static bool auto_ready(void)
{
    return cfg.ir_level>=0 && cfg.pitch_min>0 && cfg.up_level>=0 && cfg.z_min>0 && cfg.open>0 && cfg.close>0;
}
static void automatic(int argc, char **a)
{
    if (argc==3 && strcmp(a[0],"Z")==0 && strcmp(a[1],"HOME")==0 && strcmp(a[2],"CONFIRM")==0) {
        if (!state.held_known || state.held!=0) { goto empty_required; }
        clear_map(); (void)z_move(true,cfg.home,0,true); return;
    }
    if (argc==1 && (strcmp(a[0],"INIT")==0 || strcmp(a[0],"SCAN")==0)) {
        if (!state.held_known || state.held!=0) { goto empty_required; }
        if (strcmp(a[0],"INIT")==0) {
            clear_map(); if (!z_move(true,cfg.home,0,true) || !latch((uint16_t)cfg.open)) { return; }
        }
        (void)scan(); return;
    }
    if (!state.map_valid || !state.held_known) { machine_port_print("Run INIT or SCAN with an empty spindle first\n"); return; }
    if (argc==2 && strcmp(a[0],"GOTO")==0) {
        int p=tag(a[1],'P'); if (p<0) { goto invalid; } (void)go_to(p);
    } else if ((argc==1 || argc==2) && strcmp(a[0],"RETURN")==0) {
        int p=argc==1 ? return_pocket : tag(a[1],'P');
        if (state.held==0 || p<0 || p>=4 || state.inventory[p]!=0) { goto invalid; }
        (void)return_tool(p);
    } else if ((argc==2 && (strcmp(a[0],"PICK")==0 || strcmp(a[0],"CHANGE")==0)) ||
               (argc==3 && strcmp(a[0],"TRANSFER")==0)) {
        int parsed=tag(a[1],'T'); if (parsed<0) { goto invalid; } int tool=parsed+1;
        bool change=strcmp(a[0],"CHANGE")==0;
        if (change && tool==state.held) { machine_port_print("Requested tool already held\n"); return; }
        if (tool_pocket(tool)<0) { goto invalid; }
        int destination=argc==3 ? tag(a[2],'P') : -1;
        if (argc==3 && (destination<0 || state.inventory[destination]!=0)) { goto invalid; }
        if (state.held!=0) {
            if (!change || return_pocket<0 || return_pocket>=4 || state.inventory[return_pocket]!=0) { goto invalid; }
            if (!return_tool(return_pocket)) { return; }
        }
        if (destination>=0 && (!go_to(destination) || !verify_tool(0,"TRANSFER_DESTINATION_OCCUPIED"))) { return; }
        if (pick(tool) && destination>=0) { (void)return_tool(destination); }
    } else { goto invalid; }
    return;
empty_required:
    machine_port_print("Operation requires an operator-confirmed empty spindle\n"); return;
invalid:
    machine_port_print("Invalid AUTO command or inventory precondition; see HELP and LIST\n");
}
static void help(void)
{
    machine_port_print("HELP PINS STATUS READ CONFIG LIST WATCH ON/OFF\nARM BENCH | ARM AUTO CONFIRM | DISARM CONFIRM | STOP | RECOVER CONFIRM\n");
    machine_port_print("SET IR HIGH/LOW [debounce_us] | SET MAG_US 1500..20000 | SET Z_US 1500..20000\nSET MAG pitchMin pitchMax widthMin widthMax approach seekMax trim\nSET ZDIR HIGH/LOW | SET Z strokeMin strokeMax homeMax releaseMax\nSET LATCH open_us close_us settle_ms\n");
    machine_port_print("BENCH: MAG JOG/TRACE FWD/REV 1..5500 | MAG OFF\nZ JOG UP/DOWN 1..2500 | LATCH US 900..2100 | LATCH OPEN/CLOSE/OFF\nOUT IN1/IN2/IN3/IN4/STEP/DIR 0/1 (drivers disconnected)\nAUTO: INIT | Z HOME CONFIRM | SCAN | GOTO P1..P4 | RESET MAP\nPICK T1..T4 | RETURN [Pn] | TRANSFER Tn Pn | CHANGE Tn\n");
}
void machine_init(void)
{
    memset(&state,0,sizeof(state)); memset(&cfg,0,sizeof(cfg));
    cfg.ir_level=-1; cfg.up_level=-1; cfg.mag_us=APP_MAG_STEP_US;
    cfg.z_us=APP_Z_STEP_US; cfg.ir_us=APP_IR_DEBOUNCE_US;
    state.mode=DISARMED; return_pocket=-1; clear_map(); last_inputs=-1;
    machine_port_print("HH4 PS07 | DISARMED | RAM calibration unset | type HELP\n");
}
void machine_execute(char *line)
{
    if (line==NULL) { return; }
    char *a[APP_MAX_ARGUMENTS]; int argc=0; char *cursor=NULL;
    char *token=strtok_r(line," \t",&cursor);
    while (token!=NULL) {
        if ((unsigned)argc==APP_MAX_ARGUMENTS) { machine_port_print("Too many arguments\n"); return; }
        for (char *c=token;*c!='\0';++c) { *c=(char)toupper((unsigned char)*c); }
        a[argc++]=token; token=strtok_r(NULL," \t",&cursor);
    }
    if (argc==0) { return; }
    machine_poll();
    if (argc==1 && strcmp(a[0],"STOP")==0) { (void)fault("SERIAL_STOP"); return; }
    if (argc==1 && strcmp(a[0],"HELP")==0) { help(); return; }
    if (argc==1 && strcmp(a[0],"PINS")==0) {
        machine_port_print("MAG=18/19/20/21 STEP=22 DIR=23 EN=7 open-drain LOW LATCH=6\nID MSB..LSB=3/2/1 TOP=0 BOTTOM=14 IR=4; user-supplied wiring\n"); return;
    }
    if (argc==1 && strcmp(a[0],"READ")==0) { read_inputs(); return; }
    if (argc==1 && strcmp(a[0],"CONFIG")==0) { show_config(); return; }
    if (argc==1 && strcmp(a[0],"STATUS")==0) {
        machine_port_print("%s mode=%d fault=%d reason=%s map=%d pocket=%d held=%d held_known=%d Z_hold_commanded=%d latch_command_us=%u\n",
            APP_PRODUCT_NAME,state.mode,state.faulted,state.fault_reason,state.map_valid,state.pocket+1,
            state.held,state.held_known,state.z_hold_commanded,state.latch_command_us); read_inputs(); return;
    }
    if (argc==1 && strcmp(a[0],"LIST")==0) {
        if (!state.map_valid) { machine_port_print("Inventory invalid; scan required\n"); }
        else { for (unsigned i=0;i<4U;++i) { machine_port_print("P%u tool=%u\n",i+1U,state.inventory[i]); } } return;
    }
    if (argc==2 && strcmp(a[0],"WATCH")==0) {
        if (strcmp(a[1],"ON")==0) { watch=true; read_inputs(); }
        else if (strcmp(a[1],"OFF")==0) { watch=false; }
        else { machine_port_print("Use WATCH ON/OFF\n"); } return;
    }
    if (argc==2 && strcmp(a[0],"DISARM")==0 && strcmp(a[1],"CONFIRM")==0) {
        state.mode=DISARMED; state.held_known=false; clear_map();
        bool ok=machine_port_write(MACHINE_STEP,0);
        if (!release_magazine()) { ok=false; }
        if (!enable_z(false)) { ok=false; }
        machine_port_cancel_consumed();
        if (!ok) { (void)fault("DISARM_OUTPUT_FAILED"); }
        machine_port_print("DISARMED; Z hold release commanded; latch retained\n"); return;
    }
    if (argc==2 && strcmp(a[0],"RECOVER")==0 && strcmp(a[1],"CONFIRM")==0) {
        state.faulted=false; state.fault_reason[0]='\0'; state.mode=DISARMED;
        state.held_known=false; clear_map(); machine_port_cancel_consumed();
        machine_port_print("Fault cleared; disarmed; retained outputs unchanged; inspect before ARM\n"); return;
    }
    if (state.faulted) { machine_port_print("FAULT; inspect then RECOVER CONFIRM\n"); return; }
    if (strcmp(a[0],"SET")==0) { configure(argc,a); return; }
    if (strcmp(a[0],"ARM")==0) {
        if (state.mode!=DISARMED) { machine_port_print("Disarm before changing modes\n"); return; }
        if (argc==2 && strcmp(a[1],"BENCH")==0 && !state.z_hold_commanded) {
            state.mode=BENCH; machine_port_print("BENCH armed; isolated unloaded mechanisms only\n");
        } else if (argc==3 && strcmp(a[1],"AUTO")==0 && strcmp(a[2],"CONFIRM")==0) {
            if (!auto_ready()) { machine_port_print("INHIBIT_CALIBRATION_UNCONFIGURED; SET IR MAG ZDIR Z LATCH first\n"); return; }
            if (pressed(MACHINE_TOP) && pressed(MACHINE_BOTTOM)) { (void)fault("Z_ENDPOINT_OVERLAP"); return; }
            if (!output(MACHINE_STEP,0)) { return; }
            state.held=0; state.held_known=true; return_pocket=-1; clear_map(); state.mode=AUTO;
            machine_port_print("AUTO armed by operator confirmation of empty spindle and calibrated mechanism; run INIT\n");
        } else { machine_port_print("Use ARM BENCH or ARM AUTO CONFIRM; BENCH requires released Z hold\n"); } return;
    }
    if (argc==2 && strcmp(a[0],"RESET")==0 && strcmp(a[1],"MAP")==0) {
        if (state.held_known && state.held!=0) { machine_port_print("Return held tool first\n"); }
        else { clear_map(); } return;
    }
    state.busy=true;
    if (state.mode==BENCH) { bench(argc,a); }
    else if (state.mode==AUTO) { automatic(argc,a); }
    else { machine_port_print("Motion disarmed; see HELP\n"); }
    state.busy=false; machine_poll();
}
