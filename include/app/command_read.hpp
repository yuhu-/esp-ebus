// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <ebus/priority.hpp>

#include "app/command.hpp"
#include "app/ebus_accessor.hpp"

// Passive read patterns may be incomplete telegrams and must never be sent.
inline bool requestCommandRead(Command& command) {
  if (!command.getActive()) return false;
  const ebus::ByteView read_cmd = command.getReadCmd();
  if (read_cmd.empty()) return false;
  const auto id = getEbusController().enqueue(ebus::priority::send, read_cmd,
                                              command.getPendingReadId());
  if (id == 0) return false;
  command.setPendingReadId(id);
  return true;
}
