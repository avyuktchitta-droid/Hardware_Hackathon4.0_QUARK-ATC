/** @file machine.h
 * @brief Single-owner controller API; no hardware or RTOS ownership.
 */
#ifndef MACHINE_H
#define MACHINE_H
/** @brief Initializes disarmed RAM state; controller task calls once before commands. */
void machine_init(void);
/** @brief Parses and executes a command synchronously with cancellable waits.
 * @param[in,out] line Non-NULL mutable NUL-terminated line of at most 149 bytes.
 * @note Controller task only; tokens borrow line during this call.
 */
void machine_execute(char *line);
/** @brief Processes asynchronous faults, WATCH and publishes coherent state.
 * @note Controller task only; call between commands and during motion waits.
 */
void machine_poll(void);
#endif
