/** @file wireless_runtime.c
 * @brief Protected standalone hotspot; NVS credentials generated once at boot.
 * Owns Wi-Fi lifecycle, never actuators. No secrets are printed automatically.
 */
#include "wireless_runtime.h"
#include "app_config.h"
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <stdatomic.h>
#include "esp_wifi.h"
#include "esp_netif.h"
#include "esp_event.h"
#include "esp_mac.h"
#include "esp_random.h"
#include "esp_log.h"
#include "nvs.h"
#include "nvs_flash.h"

static char access_ssid[33];
static char access_password[33];
static atomic_bool credentials_ready;
static bool attempted;

/* Preserve unrelated NVS; initialization errors do not authorize erasure. */
static esp_err_t load_credentials(void)
{
    esp_err_t result = nvs_flash_init();
    if (result != ESP_OK) { return result; }
    nvs_handle_t storage;
    result = nvs_open("hh4_wifi", NVS_READWRITE, &storage);
    if (result != ESP_OK) { return result; }
    size_t length = sizeof(access_password);
    result = nvs_get_str(storage,"password",access_password,&length);
    if (result == ESP_ERR_NVS_NOT_FOUND)
    {
        static const char alphabet[] = "0123456789abcdef";
        uint8_t random_bytes[APP_WIFI_PASSWORD_BYTES / 2U];
        esp_fill_random(random_bytes,sizeof(random_bytes));
        for (size_t i=0;i<sizeof(random_bytes);++i)
        {
            access_password[2U*i]=alphabet[random_bytes[i] >> 4U];
            access_password[2U*i+1U]=alphabet[random_bytes[i] & 15U];
        }
        access_password[APP_WIFI_PASSWORD_BYTES]='\0';
        result=nvs_set_str(storage,"password",access_password);
        if (result==ESP_OK) { result=nvs_commit(storage); }
    }
    nvs_close(storage);
    if (result!=ESP_OK) { return result; }
    if (strlen(access_password)!=APP_WIFI_PASSWORD_BYTES) { return ESP_ERR_INVALID_STATE; }
    uint8_t mac[6];
    result=esp_read_mac(mac,ESP_MAC_WIFI_SOFTAP);
    if (result!=ESP_OK) { return result; }
    int written=snprintf(access_ssid,sizeof(access_ssid),"HH4-%02X%02X%02X",mac[3],mac[4],mac[5]);
    if (written<0 || (size_t)written>=sizeof(access_ssid)) { return ESP_FAIL; }
    atomic_store(&credentials_ready,true);
    return ESP_OK;
}

bool wireless_runtime_credentials(char ssid[33], char password[33])
{
    if (ssid==NULL || password==NULL || !atomic_load(&credentials_ready)) { return false; }
    memcpy(ssid,access_ssid,sizeof(access_ssid));
    memcpy(password,access_password,sizeof(access_password));
    return true;
}

bool wireless_runtime_start(void)
{
    if (attempted) { return false; }
    attempted=true;
    esp_err_t result=load_credentials();
    if (result==ESP_OK) { result=esp_netif_init(); }
    if (result==ESP_OK)
    {
        result=esp_event_loop_create_default();
        if (result==ESP_ERR_INVALID_STATE) { result=ESP_OK; }
    }
    if (result!=ESP_OK)
    {
        ESP_LOGE("wifi","Network initialization failed: %s; serial remains available",esp_err_to_name(result));
        return false;
    }
    esp_netif_t *netif=esp_netif_create_default_wifi_ap();
    if (netif==NULL) { return false; }
    wifi_init_config_t initialization=WIFI_INIT_CONFIG_DEFAULT();
    result=esp_wifi_init(&initialization);
    wifi_config_t configuration={0};
    memcpy(configuration.ap.ssid,access_ssid,strlen(access_ssid));
    configuration.ap.ssid_len=(uint8_t)strlen(access_ssid);
    memcpy(configuration.ap.password,access_password,strlen(access_password));
    configuration.ap.channel=APP_WIFI_CHANNEL;
    configuration.ap.max_connection=APP_WIFI_MAX_CLIENTS;
    configuration.ap.authmode=WIFI_AUTH_WPA2_PSK;
    configuration.ap.pairwise_cipher=WIFI_CIPHER_TYPE_CCMP;
    configuration.ap.pmf_cfg.capable=true;
    if (result==ESP_OK) { result=esp_wifi_set_storage(WIFI_STORAGE_RAM); }
    if (result==ESP_OK) { result=esp_wifi_set_mode(WIFI_MODE_AP); }
    if (result==ESP_OK) { result=esp_wifi_set_config(WIFI_IF_AP,&configuration); }
    if (result==ESP_OK) { result=esp_wifi_start(); }
    if (result!=ESP_OK)
    {
        ESP_LOGE("wifi","Hotspot startup failed: %s; serial remains available",esp_err_to_name(result));
        return false;
    }
    ESP_LOGI("wifi","Hotspot started; request WIFI INFO locally for access credentials. Web control not ready.");
    return true;
}
