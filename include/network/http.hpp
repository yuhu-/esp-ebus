// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <esp_http_server.h>

class MqttHA;

// MqttHA is passed explicitly so the static HTTP handlers can reach
// the Home Assistant service without a global.
void setupHttpHandlers(MqttHA& mqtt_ha);
void setupHttpFallbackHandlers();
bool registerUri(const char* uri, httpd_method_t method,
                 esp_err_t (*handler)(httpd_req_t*));
