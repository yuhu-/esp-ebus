// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

// Mirrors sdkconfig.defaults — only the values read by host-compiled
// sources (system_api.cpp knownTaskStack).
#define CONFIG_ESP_MAIN_TASK_STACK_SIZE 10216
#define CONFIG_MQTT_TASK_STACK_SIZE 8192
