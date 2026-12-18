/** @file wireless_runtime.h
 * @brief Independent hotspot lifecycle and explicit local credential retrieval.
 */
#ifndef WIRELESS_RUNTIME_H
#define WIRELESS_RUNTIME_H
#include <stdbool.h>
/**
 * @brief Starts persistent protected hotspot services once without machine motion.
 * @return true when hotspot started; false on storage or network failure.
 * @note Startup task only; serial remains independent on failure.
 */
bool wireless_runtime_start(void);
/**
 * @brief Copies hotspot access credentials for an explicit local terminal request.
 * @param[out] ssid Writable buffer of at least 33 bytes.
 * @param[out] password Writable buffer of at least 33 bytes.
 * @return true if credentials are ready; false for NULL or unavailable storage.
 * @note Task context; buffers are borrowed and never retained. Never publish in telemetry.
 */
bool wireless_runtime_credentials(char ssid[33], char password[33]);
#endif
