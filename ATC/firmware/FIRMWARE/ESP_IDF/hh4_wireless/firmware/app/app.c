/** @file app.c
 * @brief Starts local serial control independently of future network services.
 * Platform startup establishes inactive outputs before accepting commands.
 */
#include "app.h"
#include "controller_runtime.h"
#include "wireless_runtime.h"
#include "logger.h"

void app_start(void)
{
    if (!controller_runtime_start())
    {
        ESP_LOGE("app", "Local controller startup failed; no operation readiness established");
    }
    if (!wireless_runtime_start())
    {
        ESP_LOGW("app", "Wireless startup unavailable; local startup result is independent");
    }
}
