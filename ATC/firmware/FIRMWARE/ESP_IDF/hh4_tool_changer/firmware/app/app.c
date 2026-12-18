/** @file app.c
 * @brief Starts the HH4 runtime without requesting actuator motion.
 */
#include "app.h"
#include "machine_port.h"
#include "logger.h"
void app_start(void)
{
    if (!machine_port_start()) {
        ESP_LOGE("hh4", "Runtime initialization failed; no motion commands accepted");
    }
}
