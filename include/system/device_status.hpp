// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <ebus/types.hpp>

struct AppConfig;

class SystemMonitor;
class Mqtt;
class MqttHA;
class EspOtaManager;

/**
 * Device status model: gathers and serializes the full device status JSON.
 * Consumed by all status publishers (HTTP status API, MQTT telemetry).
 */
class DeviceStatus {
 public:
  static void setConfig(const AppConfig* config);
  static void setResetCode(uint32_t code);
  static void setEspOtaManager(EspOtaManager* manager);
  static void setMqtt(Mqtt* mqtt);
  static void setMqttHa(MqttHA* mqtt_ha);
  static void setMonitor(SystemMonitor* monitor);

  static const AppConfig& config();
  static uint32_t resetCode();
  static EspOtaManager& espOtaManager();
  static Mqtt& mqtt();
  static MqttHA& mqttHa();
  static SystemMonitor& monitor();

  static void fetchStatus(const lessjson::JsonChunkVisitor& visitor);

 private:
  static const AppConfig* config_;
  static uint32_t reset_code_;
  static EspOtaManager* esp_ota_manager_;
  static Mqtt* mqtt_;
  static MqttHA* mqtt_ha_;
  static SystemMonitor* monitor_;
};
