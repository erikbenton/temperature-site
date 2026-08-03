#ifndef __SITE_SERVER_H__
#define __SITE_SERVER_H__

#include "esp_err.h"

esp_err_t send_ws_message(const char *message);
void init_server(const char *base_path);

#endif