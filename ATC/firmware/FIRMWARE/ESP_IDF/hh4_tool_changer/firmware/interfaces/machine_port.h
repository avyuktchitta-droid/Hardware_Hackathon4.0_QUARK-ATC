/** @file machine_port.h
 * @brief Platform contract for the single-owner tool changer controller.
 * The platform owns pins, timers, RTOS objects and serial transport.
 */
#ifndef MACHINE_PORT_H
#define MACHINE_PORT_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef enum { MACHINE_MAG1, MACHINE_MAG2, MACHINE_MAG3, MACHINE_MAG4,
    MACHINE_STEP, MACHINE_DIR, MACHINE_ENABLE, MACHINE_LATCH,
    MACHINE_ID_MSB, MACHINE_ID_MID, MACHINE_ID_LSB,
    MACHINE_TOP, MACHINE_BOTTOM, MACHINE_IR } machine_signal_t;
typedef struct {
    uint64_t uptime_us;
    int mode;
    bool busy, faulted, map_valid, held_known, z_hold_commanded;
    int pocket, held;
    int64_t magazine_half_steps;
    uint32_t z_pulses;
    uint16_t latch_command_us;
    uint8_t inputs, inventory[4];
    char fault_reason[96];
} machine_snapshot_t;
/** @brief Starts the platform once, allocating bounded SDK resources for its lifetime.
 * @return true when pins, console, timers and tasks start; false on initialization failure.
 * @note Called once at boot; no actuation is requested by startup.
 */
bool machine_port_start(void);
/** @brief Reads an electrical input level.
 * @param[in] signal Valid input signal from MACHINE_ID_MSB through MACHINE_IR.
 * @return Electrical level, zero or one; invalid signals return zero.
 */
int machine_port_read(machine_signal_t signal);
/** @brief Commands an output; only the controller task may call this.
 * @param[in] signal Output from MACHINE_MAG1 through MACHINE_DIR.
 * @param[in] level Electrical level, zero or one.
 * @return true on success; false for invalid arguments or GPIO failure.
 */
bool machine_port_write(machine_signal_t signal, int level);
/** @brief Commands Z driver enable using open-drain LOW or released input pull-up.
 * @param[in] enabled true commands hold, false releases hold.
 * @return true on success; false on GPIO configuration failure.
 */
bool machine_port_enable(bool enabled);
/** @brief Sets the independent latch PWM; zero stops PWM at LOW.
 * @param[in] pulse_us Zero or 900..2100 microseconds; command is retained after return.
 * @return true on success; false on invalid argument or PWM failure.
 */
bool machine_port_latch(uint16_t pulse_us);
/** @brief Waits on a one-shot timer, yielding the controller task.
 * @param[in] interval_us 1..1000000 microseconds.
 * @param[in] step_pulse If true, raises STEP and timer callback lowers it.
 * @return true on completion; false on timer/GPIO failure or completion timeout.
 * @note Timer dispatch latency can lengthen pulses; external measurement is owed.
 */
bool machine_port_wait(uint32_t interval_us, bool step_pulse);
/** @brief Returns monotonic microseconds since boot.
 * @return 64-bit uptime in microseconds.
 */
uint64_t machine_port_now_us(void);
/** @brief Returns pending asynchronous STOP or overlap reason.
 * @return Borrowed static reason string, or NULL when cancellation is not pending.
 */
const char *machine_port_cancel_reason(void);
/** @brief Clears a consumed cancellation and discards all queued commands.
 * @note Controller task only, after fault entry; does not alter outputs.
 */
void machine_port_cancel_consumed(void);
/** @brief Enqueues a bounded formatted console message, dropping on congestion.
 * @param[in] format Non-NULL printf-style format; borrowed only during call.
 * @param[in] ... Arguments matching format.
 * @note Never waits for the serial host. Controller task only.
 */
void machine_port_print(const char *format, ...);
/** @brief Replaces the latest telemetry snapshot without waiting.
 * @param[in] snapshot Non-NULL borrowed source, copied during the call.
 */
void machine_port_publish(const machine_snapshot_t *snapshot);
#endif
