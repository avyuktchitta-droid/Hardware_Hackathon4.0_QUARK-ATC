/** @file control_link.h
 * @brief Bounded command ingress shared by local and wireless transports.
 * The platform retains actuator ownership in its controller task.
 */
#ifndef CONTROL_LINK_H
#define CONTROL_LINK_H
#include <stdbool.h>
#include <stddef.h>
/**
 * @brief Submits one complete command without waiting for execution.
 * @param[in] text Borrowed command bytes, not retained after this call.
 * @param[in] length Number of bytes, from 1 through APP_LINE_BYTES minus one.
 * @return true if queued or STOP cancellation requested; false if invalid,
 * busy, uninitialized, or the bounded queue is full.
 * @note Thread-safe task context only. Acceptance does not mean completion.
 */
bool control_link_submit(const char *text, size_t length);
#endif
