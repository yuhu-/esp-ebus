// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <ebus.hpp>
#include <ebus/types.hpp>
#include <functional>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include "app/command.hpp"

using DataUpdatedCallback = std::function<void(std::string_view key)>;
using DataUpdatedLogCallback = std::function<void(std::string_view key)>;

using CommandChangedCallback = std::function<void(Command* command)>;

using MatchingCommands = ebus::StaticVector<Command*, 16>;

enum class CommandActivityFilter { active, inactive, both };

struct FieldOverride {
  uint16_t key_id = 0;
  uint8_t field_idx = 0;
  float min_override = std::numeric_limits<float>::quiet_NaN();
  float max_override = std::numeric_limits<float>::quiet_NaN();
};

class CommandManager {
 public:
  static bool initFileSystem();

  void setDataUpdatedCallback(DataUpdatedCallback callback);
  void setDataUpdatedLogCallback(DataUpdatedLogCallback callback);

  void setCommandChangedCallback(CommandChangedCallback callback);
  void setCommandRemovedCallback(CommandChangedCallback callback);

  bool insertCommand(Command command);
  void removeCommand(std::string_view key);
  void removeAll();

  Command* findCommand(std::string_view key);
  Command* findCommand(uint16_t poll_id);
  MatchingCommands findMatchingCommands(ebus::ByteView master,
                                        CommandActivityFilter activity_filter);

  int64_t loadCommands();
  int64_t loadCommandsFrom(const char* path);
  int64_t saveCommands() const;
  int64_t wipeCommands();

  void fetchCommands(const lessjson::JsonChunkVisitor& visitor) const;

  template <typename Func>
  void forEachCommand(Func&& func) const {
    std::lock_guard<std::recursive_mutex> lock(mutex_);
    for (size_t i = 0; i < commands_.size(); i++) {
      func(&commands_[i]);
    }
  }

  size_t getActiveCommands() const;
  size_t getPassiveCommands() const;
  size_t getCommandCount() const;

  Command* nextActiveCommand();

  void updateData(const ebus::ProtocolInfo& info);

  bool queueWrite(std::string_view key, ebus::ByteView message);
  void handleWriteResult(const ebus::ProtocolInfo& info);

  void fetchValues(const lessjson::JsonChunkVisitor& visitor) const;

  // Min/Max override storage (separate from Command to save memory)
  float getFieldMinOverride(uint16_t key_id, size_t field_idx) const;
  float getFieldMaxOverride(uint16_t key_id, size_t field_idx) const;
  void setFieldMinOverride(uint16_t key_id, size_t field_idx, float min_val);
  void setFieldMaxOverride(uint16_t key_id, size_t field_idx, float max_val);
  void removeFieldOverrides(uint16_t key_id);
  void clearFieldOverrides();

 private:
#ifndef COMMAND_CAPACITY
  static constexpr size_t command_capacity_ = 64;
#else
  static constexpr size_t command_capacity_ = COMMAND_CAPACITY;
#endif

#ifndef OVERRIDE_FIELD_CAPACITY
  static constexpr size_t override_field_capacity_ = 16;
#else
  static constexpr size_t override_field_capacity_ = OVERRIDE_FIELD_CAPACITY;
#endif

  mutable std::recursive_mutex mutex_;

  ebus::StaticVector<Command, command_capacity_> commands_;
  ebus::StaticVector<FieldOverride, override_field_capacity_> field_overrides_;

  DataUpdatedCallback data_updated_callback_ = nullptr;
  DataUpdatedLogCallback data_updated_log_callback_ = nullptr;

  CommandChangedCallback command_changed_callback_ = nullptr;
  CommandChangedCallback command_removed_callback_ = nullptr;

  // Set when a load consumed pre-rename or pre-split input (a write_type
  // header column or key, legacy read_cmd rows, or the retired id/wid
  // columns/keys); the boot/load path rewrites the file once so subsequent
  // loads see only write_encoding and the split schema.
  bool legacy_rewrite_pending_ = false;

  void deserializeCommands(FILE* file);

  // Reclaims StringPool strings and FieldArena slots no longer owned by
  // any command (after a removal, a rejected insert, or a replaced
  // command). Derives marks from commands_ plus the field overrides, so
  // shared strings and live field rows survive.
  void sweepStringPool();
};

extern CommandManager command_manager;
