#include <stdio.h>
#include <stdlib.h>
#include "wifi_connect.h"
#include "nvs_flash.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "mdns.h"
#include "i2c_lm75a.h"
#include "esp_vfs.h"
#include "esp_vfs_fat.h"
#include "cJSON.h"

const char *TAG = "SERVER";
static httpd_handle_t server = NULL;

static const char *BASE_PATH = "/store";

static esp_err_t on_default_url(httpd_req_t *req)
{
    ESP_LOGI(TAG, "URL: %s", req->uri);

    char path[600];
    memset(path, 0, sizeof(path));

    sprintf(path, "/store%s", req->uri);
    char *ext = strrchr(req->uri, '.');

    if (ext)
    {
        // set the MIME type
        if (strcmp(ext, ".css") == 0)
            httpd_resp_set_type(req, "text/css");
        if (strcmp(ext, ".js") == 0)
            httpd_resp_set_type(req, "text/javascript");
        if (strcmp(ext, ".png") == 0)
            httpd_resp_set_type(req, "image/png");
        if (strcmp(ext, ".jpg") == 0)
            httpd_resp_set_type(req, "image/jpg");
        if (strcmp(ext, ".svg") == 0)
            httpd_resp_set_type(req, "image/svg+xml");
    }

    FILE *file = fopen(path, "r");
    if (file == NULL)
    {
        // no file specified, so default to index.html
        file = fopen("/store/index.html", "r");
        if (file == NULL)
        {
            // TODO: return error page?
            httpd_resp_send_404(req);
            return ESP_FAIL;
        }
    }

    char buffer[1024];
    int bytes_read = 0;
    while ((bytes_read = fread(buffer, sizeof(char), sizeof(buffer), file)) > 0)
    {
        httpd_resp_send_chunk(req, buffer, bytes_read);
    }
    fclose(file);

    httpd_resp_send_chunk(req, NULL, 0);

    return ESP_OK;
}

static esp_err_t on_temperature_url(httpd_req_t *req)
{
    float temperature;
    char buffer[100];
    memset(buffer, 0, sizeof(buffer));
    ESP_LOGI(TAG, "URL: %s", req->uri);

    esp_err_t res = get_temperature_f(&temperature);

    if (res == ESP_OK)
    {

        cJSON *payload_json = cJSON_CreateObject();
        cJSON_AddNumberToObject(payload_json, "temperature", temperature);
        char *body = cJSON_Print(payload_json);
        printf("body: %s\n", body);
        httpd_resp_set_status(req, HTTPD_200);
        httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
        cJSON_Delete(payload_json);
        return ESP_OK;
    }

    return ESP_FAIL;
}

static void init_server(void)
{
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.uri_match_fn = httpd_uri_match_wildcard;
    ESP_ERROR_CHECK(httpd_start(&server, &config));

    httpd_uri_t temperature_url = {
        .uri = "/api/temperature",
        .method = HTTP_GET,
        .handler = on_temperature_url};

    httpd_uri_t default_url = {
        .uri = "/*",
        .method = HTTP_GET,
        .handler = on_default_url};

    httpd_register_uri_handler(server, &temperature_url);
    httpd_register_uri_handler(server, &default_url);
}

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

    init_server();
}
