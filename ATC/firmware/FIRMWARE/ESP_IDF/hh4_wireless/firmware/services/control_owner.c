/** @file control_owner.c
 * @brief Pure exclusive-owner transitions; owns no RTOS or actuator resources.
 */
#include "control_owner.h"
#include <stddef.h>

bool control_owner_acquire(control_owner_state_t *state, control_owner_t requester, bool busy)
{
    if (state == NULL || (requester != CONTROL_OWNER_SERIAL && requester != CONTROL_OWNER_WIFI))
    {
        return false;
    }
    if (state->takeover_pending)
    {
        return false;
    }
    if (state->owner == requester)
    {
        return true;
    }
    if (state->owner != CONTROL_OWNER_NONE || busy)
    {
        return false;
    }
    state->owner = requester;
    return true;
}

bool control_owner_take_serial(control_owner_state_t *state)
{
    if (state == NULL || state->owner != CONTROL_OWNER_WIFI || state->takeover_pending)
    {
        return false;
    }
    state->owner = CONTROL_OWNER_NONE;
    state->takeover_pending = true;
    return true;
}

void control_owner_fault_entered(control_owner_state_t *state)
{
    if (state != NULL && state->takeover_pending)
    {
        state->owner = CONTROL_OWNER_SERIAL;
        state->takeover_pending = false;
    }
}
