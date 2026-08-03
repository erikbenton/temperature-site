#include <stdlib.h>
#include <stdio.h>
#include "server.h"
#include "cJSON.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "i2c_lm75a.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#define WS_BUFFER_SIZE 100
#define WS_MAX_SIZE 1024
#define START_TASK 'S'
#define STOP_TASK 'X'

const char *TAG = "SERVER";
static httpd_handle_t server = NULL;
static char index_location[255];
static int client_session_id;
TaskHandle_t periodic_handler = NULL;

typedef struct PERIODIC_PARAMS_STRUCT
{
    TickType_t period_ms;
} PeriodicParams_t;

// configure the task params
PeriodicParams_t periodic_params = {
    .period_ms = 1000}; // 1 sec makes it easy to see period precision

esp_err_t send_ws_message(const char *message)
{
    ESP_LOGI(TAG, "Sending message: %s\n", message);
    if (!client_session_id)
    {
        ESP_LOGE(TAG, "No client session id");
        return ESP_FAIL;
    }

    httpd_ws_frame_t ws_message = {
        .final = true,
        .fragmented = false,
        .len = strlen(message),
        .payload = (uint8_t *)message,
        .type = HTTPD_WS_TYPE_TEXT};

    return httpd_ws_send_frame_async(server, client_session_id, &ws_message);
}

void periodic_task(void *pxPeriodicParams)
{
    uint32_t task_state = STOP_TASK;
    float temperature;

    // get the period from the params
    PeriodicParams_t params = *(PeriodicParams_t *)pxPeriodicParams;
    TickType_t start_task = xTaskGetTickCount();
    for (;;)
    {
        // if the task is stopped, wait indefinitely
        if (task_state == STOP_TASK)
        {
            ESP_LOGI(TAG, "Task stopped and waiting. Period: %d", params.period_ms);
            xTaskNotifyWait(0, 0, &task_state, portMAX_DELAY);

            // if the task is restarted
            if (task_state == START_TASK)
            {
                // update task start time
                start_task = xTaskGetTickCount();
                ESP_LOGI(TAG, "Task restarted.");
            }
        }
        else
        {
            // Do the thing...
            esp_err_t i2c_res = get_temperature_f(&temperature);
            if (i2c_res == ESP_OK)
            {
                cJSON *payload_json = cJSON_CreateObject();
                cJSON_AddNumberToObject(payload_json, "temperature", temperature);
                char *payload = cJSON_Print(payload_json);
                cJSON_Delete(payload_json);
                send_ws_message(payload);
            }
            else
            {
                ESP_LOGE(TAG, "Failure connecting to I2C device: %d", i2c_res);
            }

            // set up a TaskDelay for the period length
            vTaskDelayUntil(&start_task, pdMS_TO_TICKS(params.period_ms));

            // check the task state
            xTaskNotifyWait(0x00, 0x00, &task_state, 0);
        }
    }
}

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
        file = fopen(index_location, "r");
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
        cJSON_Delete(payload_json);
        printf("body: %s\n", body);
        httpd_resp_set_status(req, HTTPD_200);
        httpd_resp_send(req, body, HTTPD_RESP_USE_STRLEN);
        return ESP_OK;
    }

    return ESP_FAIL;
}

static esp_err_t on_web_socket_url(httpd_req_t *req)
{
    char buffer[WS_BUFFER_SIZE];
    memset(buffer, 0, sizeof(buffer));
    if (req->content_len < WS_BUFFER_SIZE)
    {
        ESP_LOGI(TAG, "Toggle received");
        httpd_req_recv(req, buffer, req->content_len);
        cJSON *payload = cJSON_Parse(buffer);
        if (payload != NULL)
        {
            cJSON *connected_json = cJSON_GetObjectItem(payload, "connected");
            bool connected = cJSON_IsTrue(connected_json);
            ESP_LOGI(TAG, "Connected %d", connected);
            if (connected)
            {
                if (xTaskNotify(periodic_handler, START_TASK, eSetValueWithOverwrite) == pdTRUE)
                {
                    ESP_LOGI(TAG, "Started task");
                }
                else
                {
                    ESP_LOGE(TAG, "Unable to start task.");
                }
            }
            else
            {
                ESP_LOGI(TAG, "Stopping task");
                if (xTaskNotify(periodic_handler, STOP_TASK, eSetValueWithOverwrite) == pdTRUE)
                {
                    ESP_LOGI(TAG, "Stopped task");
                }
                else
                {
                    ESP_LOGI(TAG, "Unable to stop task.");
                }
            }
            httpd_resp_set_status(req, HTTPD_204);
            httpd_resp_send(req, NULL, 0);
        }

        cJSON_Delete(payload);
    }
    return ESP_OK;
}

static esp_err_t on_web_socket_connect_url(httpd_req_t *req)
{
    client_session_id = httpd_req_to_sockfd(req);

    if (req->method == HTTP_GET)
    {
        return ESP_OK;
    }

    httpd_ws_frame_t ws_packet;
    memset(&ws_packet, 0, sizeof(httpd_ws_frame_t));
    ws_packet.type = HTTPD_WS_TYPE_TEXT;
    ws_packet.payload = malloc(WS_MAX_SIZE);
    httpd_ws_recv_frame(req, &ws_packet, WS_MAX_SIZE);
    printf("ws payload: %.*s\n", ws_packet.len, ws_packet.payload);
    free(ws_packet.payload);

    char *response = "connected";
    client_session_id = httpd_req_to_sockfd(req);
    httpd_ws_frame_t ws_response = {
        .final = true,
        .fragmented = false,
        .type = HTTPD_WS_TYPE_TEXT,
        .payload = (uint8_t *)response,
        .len = strlen(response)};

    return httpd_ws_send_frame(req, &ws_response);
}

void init_endpoints(void)
{
    httpd_uri_t temperature_url = {
        .uri = "/api/temperature",
        .method = HTTP_GET,
        .handler = on_temperature_url};

    httpd_uri_t web_socket_url = {
        .uri = "/ws/connect",
        .method = HTTP_POST,
        .handler = on_web_socket_url};

    httpd_uri_t web_socket_connect_url = {
        .uri = "/ws",
        .method = HTTP_GET,
        .handler = on_web_socket_connect_url,
        .is_websocket = true};

    httpd_uri_t default_url = {
        .uri = "/*",
        .method = HTTP_GET,
        .handler = on_default_url};

    httpd_register_uri_handler(server, &temperature_url);
    httpd_register_uri_handler(server, &web_socket_url);
    httpd_register_uri_handler(server, &web_socket_connect_url);
    httpd_register_uri_handler(server, &default_url);
}

void init_server(const char *base_path)
{
    sprintf(index_location, "%s/index.html", base_path);
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.uri_match_fn = httpd_uri_match_wildcard;
    ESP_ERROR_CHECK(httpd_start(&server, &config));

    init_endpoints();

    // Create the tasks
    xTaskCreate(periodic_task, "Periodic Task", 2048, (void *)&periodic_params, 1, &periodic_handler);
}