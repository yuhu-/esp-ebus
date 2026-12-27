// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <esp_http_server.h>

class StatusApi {
 public:
  explicit StatusApi();

  static bool registerHandlers(httpd_handle_t server);

 private:
  static esp_err_t handleStatusPage(httpd_req_t* req);
  static esp_err_t handleHealth(httpd_req_t* req);
};
