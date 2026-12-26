// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#if defined(EBUS_INTERNAL)

#include <cstddef>
#include <ebus/static_vector.hpp>

namespace command_types {

#ifndef COMMAND_MAX_FIELDS
inline constexpr size_t max_fields = 4;
#else
inline constexpr size_t max_fields = COMMAND_MAX_FIELDS;
#endif

struct FieldRef {
  uint16_t name_id = 0;
  uint8_t profile_idx = 0;
  uint8_t position = 0;
  // Home Assistant - per-field (0 = no HA profile)
  uint8_t ha_profile_idx = 0;
  // Packed bit-name list (StringPool id, 0 = none): names joined by 0x1f
  // in bit-index order (bit i = i-th segment). One wire byte expands to
  // one JSON key / MQTT topic / HA entity per bit at payload time.
  uint16_t bits_str_id = 0;
  // Fixed wire bytes (`const`, StringPool id of hex, 0 = absent).
  uint16_t const_str_id = 0;
  bool const_present = false;
  // Raw presentation: skip sentinel-to-null mapping in decode, return the
  // raw numeric value instead. Opt-in per field (default false).
  bool raw = false;
};

using FieldVector = ebus::StaticVector<FieldRef, max_fields>;
}  // namespace command_types

#endif
