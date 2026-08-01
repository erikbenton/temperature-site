#include <stdio.h>
#include <stdlib.h>
#include "wifi_connect.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "mdns.h"
#include "i2c_lm75a.h"

const char *TAG = "SERVER";
static httpd_handle_t server = NULL;

static esp_err_t on_default_url(httpd_req_t *req)
{
    float temperature;
    char buffer[100];
    memset(buffer, 0, sizeof(buffer));
    ESP_LOGI(TAG, "URL: %s", req->uri);

    esp_err_t res = get_temperature_f(&temperature);

    if (res == ESP_OK)
    {
        snprintf(buffer, sizeof(buffer), "The temperature is %.1f F\n", temperature);
        httpd_resp_sendstr(req, buffer);
        return ESP_OK;
    }

    return ESP_FAIL;
}

static void init_server(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();

    ESP_ERROR_CHECK(httpd_start(&server, &config));

    httpd_uri_t default_url = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = on_default_url};

    httpd_register_uri_handler(server, &default_url);
}

void start_mdns_service(void)
{
    mdns_init();
    mdns_hostname_set(CONFIG_HOST_SITE_NAME);
    mdns_instance_name_set(CONFIG_HOST_INSTANCE_NAME);
}

void app_main(void)
{
    ESP_ERROR_CHECK(nvs_flash_init());

    init_i2c_lm75a();

    wifi_connect_init();

    // Configure the Wifi SSID and password in the menuconfig
    ESP_ERROR_CHECK(wifi_connect_sta(CONFIG_WIFI_SSID, CONFIG_WIFI_PASSWORD, 10000));

    start_mdns_service();
    init_server();
}
