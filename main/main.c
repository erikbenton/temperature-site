#include <stdio.h>
#include <stdlib.h>
#include "wifi_connect.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "mdns.h"
#include "i2c_lm75a.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "server.c"

static const char *BASE_PATH = "/store";

void start_mdns_service(void)
{
    ESP_ERROR_CHECK(mdns_init());
    ESP_ERROR_CHECK(mdns_hostname_set(CONFIG_HOST_SITE_NAME));
    ESP_ERROR_CHECK(mdns_instance_name_set(CONFIG_HOST_INSTANCE_NAME));
}

esp_err_t mount_fs(void)
{
    esp_vfs_fat_mount_config_t esp_vfs_fat_mount_config = {
        .allocation_unit_size = CONFIG_WL_SECTOR_SIZE,
        .max_files = 5, // somewhat arbitrary
        .format_if_mount_failed = true};

    return esp_vfs_fat_spiflash_mount_ro(BASE_PATH, "storage", &esp_vfs_fat_mount_config);
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());

    init_i2c_lm75a();

    wifi_connect_init();

    // Configure the Wifi SSID and password in the menuconfig
    ESP_ERROR_CHECK(wifi_connect_sta(CONFIG_WIFI_SSID, CONFIG_WIFI_PASSWORD, 10000));

    start_mdns_service();

    mount_fs();

    init_server(BASE_PATH);
}
