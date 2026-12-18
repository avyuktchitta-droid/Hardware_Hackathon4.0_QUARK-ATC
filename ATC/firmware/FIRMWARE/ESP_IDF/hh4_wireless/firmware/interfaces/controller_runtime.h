/** @file controller_runtime.h
 * @brief Starts independent local controller services without requesting motion.
 */
#ifndef CONTROLLER_RUNTIME_H
#define CONTROLLER_RUNTIME_H
#include <stdbool.h>
/**
 * @brief Initializes safe outputs and starts local serial/controller tasks once.
 * @return true when initialized; false if hardware or task setup fails.
 * @note Called once at boot. Does not wait for a USB host or arm the machine.
 */
bool controller_runtime_start(void);
#endif
