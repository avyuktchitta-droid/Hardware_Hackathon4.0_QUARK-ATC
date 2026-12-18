/** @file control_owner.h
 * @brief Exclusive serial/wireless authority policy; caller serializes all access.
 */
#ifndef CONTROL_OWNER_H
#define CONTROL_OWNER_H
#include <stdbool.h>
typedef enum { CONTROL_OWNER_NONE, CONTROL_OWNER_SERIAL, CONTROL_OWNER_WIFI } control_owner_t;
typedef struct { control_owner_t owner; bool takeover_pending; } control_owner_state_t;
/**
 * @brief Acquires an unowned idle controller or retains current ownership.
 * @param[in,out] state Caller-owned initialized state; NULL is rejected.
 * @param[in] requester SERIAL or WIFI; NONE is rejected.
 * @param[in] busy True if execution or queued work is outstanding.
 * @return true if requester owns control; false otherwise.
 * @note Does not preempt another owner. Caller must serialize access.
 */
bool control_owner_acquire(control_owner_state_t *state, control_owner_t requester, bool busy);
/**
 * @brief Revokes Wi-Fi authority and begins explicit serial takeover.
 * @param[in,out] state Caller-owned state; NULL is rejected.
 * @return true when a STOP fault must be requested, false otherwise.
 * @note Caller must cancel and purge pending work before completing takeover.
 */
bool control_owner_take_serial(control_owner_state_t *state);
/**
 * @brief Completes pending takeover after the controller has entered its fault.
 * @param[in,out] state Caller-owned state; NULL is ignored.
 * @note Grants serial authority only; never clears faults or commands outputs.
 */
void control_owner_fault_entered(control_owner_state_t *state);
#endif
