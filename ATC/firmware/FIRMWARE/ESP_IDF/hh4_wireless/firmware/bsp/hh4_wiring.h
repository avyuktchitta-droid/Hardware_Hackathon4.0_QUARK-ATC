/** @file hh4_wiring.h
 * @brief Operator-supplied tool changer wiring, distinct from the selected devkit peripherals.
 * Active-low switches and open-drain enable come from HH4_GlyphC6.ino.
 */
#ifndef HH4_WIRING_H
#define HH4_WIRING_H
#include "app_config.h"
#define BOARD_HH4_OUTPUT_PINS { APP_MAG1_GPIO, APP_MAG2_GPIO, APP_MAG3_GPIO, APP_MAG4_GPIO, APP_STEP_GPIO, APP_DIR_GPIO }
#define BOARD_HH4_INPUT_PINS { APP_ID_MSB_GPIO, APP_ID_MID_GPIO, APP_ID_LSB_GPIO, APP_TOP_GPIO, APP_BOTTOM_GPIO, APP_IR_GPIO }
#define BOARD_HH4_SWITCH_ACTIVE_LEVEL 0
#define BOARD_HH4_ENABLE_ACTIVE_LEVEL 0
#endif
