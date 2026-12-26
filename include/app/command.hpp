// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#if defined(EBUS_INTERNAL)

#include <ebus/data_types.hpp>
#include <ebus/static_vector.hpp>
#include <ebus/types.hpp>
#include <lessjson/json_reader.hpp>
#include <lessjson/json_writer.hpp>
#include <limits>
#include <string>
#include <string_view>

#include "app/data_profile.hpp"
#include "app/field_ref.hpp"
#include "app/ha_profile.hpp"
#include "system/string_pool.hpp"

namespace command_types {
enum class Encoding : uint8_t { simple, weishaupt, invalid };
}  // namespace command_types

static_assert(command_types::max_fields <= 255,
              "Command::fields_count_ must fit uint8_t");

using PollSequence =
    ebus::SequenceImpl<ebus::detail::SequenceLimits::poll_capacity>;

class Command {
 public:
  const uint32_t& getSessionId() const;
  void setSessionId(const uint32_t id);

  const uint16_t& getPollId() const;
  void setPollId(const uint16_t id);

  const uint32_t& getLast() const;
  void setLast(const uint32_t time);

  ebus::ByteView getData() const;
  void setData(ebus::ByteView data);

  std::string_view getKey() const;
  uint16_t getKeyId() const;
  std::string_view getName() const;

  // Visits every StringPool id owned by this command (key, name and the
  // per-field name/bits/const strings); CommandManager derives
  // StringPool::sweep() marks from this after removals.
  template <typename Fn>
  void forEachPoolId(Fn&& fn) const {
    fn(key_id_);
    fn(name_id_);
    for (const auto& field : fields()) {
      fn(field.name_id);
      fn(field.bits_str_id);
      fn(field.const_str_id);
    }
  }

  // Compact telegram identity: zz + id (read) + wid (write).
  // Wire telegrams are built on demand; NN is derived from the id length
  // unless an explicit override (nn_ovr) was parsed.
  ebus::ByteView getZz() const;
  ebus::ByteView getId() const;
  ebus::ByteView getWid() const;
  // Explicit read-NN override (legacy read_cmd where NN != len(id)-2).
  bool hasNnOverride() const;
  ebus::ByteView getNn() const;

  bool hasWriteCmd() const;
  bool canWriteWithoutValue() const;

  // Builds the read master telegram ZZ id[0] id[1] NN id[2..] into out;
  // returns the length, or 0 when there is no id or cap is too small.
  size_t buildReadCmd(uint8_t* out, size_t cap) const;
  // Builds the complete write master telegram ZZ wid[0] wid[1] NN
  // wid[2..] + value with NN = len(wid)-2 + value.size() (always
  // derived; the legacy write_cmd NN byte is discarded at parse time).
  // Simple write_encoding only; empty when the command is not writable.
  ebus::Sequence buildWriteCmd(ebus::ByteView value) const;

  // Builds the full write frame for the command's write_encoding: buildWriteCmd
  // for simple, the weishaupt 5023 encoding for weishaupt. Empty for
  // read-only commands, unsupported empty values and rejected encodings.
  ebus::Sequence buildWriteSequence(const class CommandManager& manager,
                                    ebus::ByteView value) const;

  command_types::Encoding getWriteEncoding() const { return write_encoding_; }
  const char* getWriteEncodingName() const;

  uint32_t getPendingReadId() const { return pending_read_id_; }
  void setPendingReadId(uint32_t id) { pending_read_id_ = id; }

  uint32_t getWriteSessionId() const { return write_session_id_; }
  void setWriteSessionId(uint32_t id) { write_session_id_ = id; }

  bool getActive() const;
  const uint16_t& getInterval() const;
  bool getMaster() const;

  const DataProfile* getFieldProfile(size_t i) const;
  const char* getFieldName(size_t i) const;
  size_t getFieldPosition(size_t i) const;
  ebus::DataType getFieldDatatype(size_t i) const;
  float getFieldDivider(size_t i) const;
  float getFieldMin(size_t i) const;
  float getFieldMax(size_t i) const;
  uint8_t getFieldDigits(size_t i) const;
  const char* getFieldUnit(size_t i) const;
  size_t getFieldCount() const;
  size_t getFieldIndex(std::string_view name) const;

  // Per-field HA accessors
  bool hasFieldHA(size_t i) const;
  const HAProfile* getFieldHAProfile(size_t i) const;
  std::string_view getFieldHAProfileName(size_t i) const;

  // Raw presentation flag for field i (out of range reads false).
  bool isFieldRaw(size_t i) const;

  // Fixed-value (`const`) flag for field i: writes pad the stored wire
  // bytes instead of taking client input (out of range reads false).
  bool isFieldConst(size_t i) const;

  // Bit-map accessors (field i carries a `bits` name→index map).
  bool hasFieldBits(size_t i) const;
  // Number of bits (0 when the field has no map). Max 8 (BI0..BI7).
  size_t getFieldBitCount(size_t i) const;
  // Name of bit `bit` (index = position in the packed list). Empty when
  // out of range or the field has no map.
  std::string_view getFieldBitName(size_t i, size_t bit) const;
  // Decoded whole-byte value of field i (bit extraction source);
  // false when undecodable / out of range.
  bool getFieldByteValue(size_t i, uint8_t& out) const;
  // Writes one JSON key per bit of field i: {"<bitname>":0|1,...}.
  // Returns false (writes nothing) when the field has no map.
  bool writeFieldBits(lessjson::JsonWriter& writer, size_t i) const;

  bool matches(ebus::ByteView master_view) const;

  void writeFieldValue(lessjson::JsonWriter& writer, size_t i) const;
  // Writes "text" with the HA enum display name when the decoded number
  // maps (key_value_pairs); returns false (writes nothing) otherwise.
  bool writeFieldText(lessjson::JsonWriter& writer, size_t i) const;
  void writeValuePayload(lessjson::JsonWriter& writer) const;
  // Raw (unquoted, unescaped) text of field i; "null" when undecodable.
  std::string getFieldPlain(size_t i) const;

  void getValueJson(lessjson::JsonWriter& writer) const;

  ebus::Sequence getVectorFromJson(std::string_view json) const;
  ebus::Sequence getVectorFromValue(std::string_view value_json,
                                    size_t field_idx = 0) const;
  // Multi-field one-shot write: {"field":value,...}. Every field must
  // be present (ign/ign_* fillers auto-pad with 0), unknown or missing
  // keys reject the whole payload; fields encode in ascending position
  // order into a single concatenated value.
  ebus::Sequence getVectorFromObject(std::string_view object_json) const;
  // Encodes one raw JSON scalar for field i (range-checked numeric,
  // exact-bytes string/hex).
  ebus::Sequence encodeFieldRaw(std::string_view raw, size_t field_idx) const;
  ebus::Sequence getVectorFromDouble(double value, size_t field_idx = 0) const;
  ebus::Sequence getVectorFromString(std::string_view value,
                                     size_t field_idx = 0) const;

  size_t writeLogMessage(char* buf, size_t len) const;

  static Command fromJson(lessjson::JsonReader& reader);
  // legacy: rows carry read_cmd/write_cmd wire hex instead of zz/pbsb/dx.
  // has_nn: compact rows include the optional nn column (see saveCommands;
  // sniffed from the header row by the loaders).
  // split: rows carry the split pbsb/dx/wpbsb/wdx columns; without it compact
  // rows use the pre-split id/wid columns (read path for one-shot migration).
  static Command fromTabular(lessjson::JsonReader& reader, bool legacy,
                             bool has_nn = true, bool split = false);

  // Validates a full command object. The strict form (default) rejects the
  // retired write_type key and the retired id/wid keys; the loader passes
  // allow_legacy so stored files in the pre-rename/pre-split schema still
  // parse, reporting used_legacy when any legacy key was consumed so the
  // caller can rewrite the file once.
  static std::string_view evaluate(lessjson::JsonReader& reader,
                                   bool allow_legacy = false,
                                   bool* used_legacy = nullptr);

 private:
  // Parsers shared by fromJson/fromTabular. The split pbsb/dx and
  // wpbsb/wdx halves concatenate to the same 2..6 byte id/wid layout
  // (PB SB DD...); legacy read_cmd/write_cmd carry the full wire
  // hex (ZZ PB SB NN D...): read keeps NN only when it differs from
  // len(id)-2 (explicit override); write discards its NN byte - the
  // value length is unknowable at parse time, so buildWriteCmd always
  // derives NN from the wid length plus the encoded value length.
  // Decode field i's fixed `const` bytes into a caller-owned buffer.
  size_t fieldConstBytes(size_t i, uint8_t (&out)[16]) const;

  // intern() with loud failure: a non-empty value that does not fit the
  // pool marks this command invalid (logged once) so insertCommand()
  // rejects it instead of storing id-0 strings.
  uint16_t internOrReject(std::string_view value);
  void markPoolFull();

  // Moves parsed FieldRefs into the FieldArena; the command keeps only
  // the run's (offset, count). On arena exhaustion the row is marked
  // invalid via markArenaFull() so insertCommand() rejects it instead
  // of storing a command with truncated fields.
  void adoptFields(const command_types::FieldVector& fields);
  void markArenaFull();

  friend class CommandManager;  // sweep derives arena marks from storage

  // Read-only view over this command's contiguous FieldArena range.
  struct FieldView {
    const command_types::FieldRef* data;
    uint8_t count;
    size_t size() const { return count; }
    bool empty() const { return count == 0; }
    const command_types::FieldRef& operator[](size_t i) const {
      return data[i];
    }
    const command_types::FieldRef* begin() const { return data; }
    const command_types::FieldRef* end() const { return data + count; }
  };
  FieldView fields() const;

  void setIdBytes(ebus::ByteView bytes);
  void setWidBytes(ebus::ByteView bytes);
  void setLegacyReadCmd(ebus::ByteView bytes);
  void setLegacyWriteCmd(ebus::ByteView bytes);

  uint32_t session_id_ = 0;
  uint32_t pending_read_id_ = 0;
  uint32_t write_session_id_ = 0;
  uint16_t poll_id_ = 0;
  uint32_t last_ = 0;
  PollSequence data_;

  uint16_t key_id_ = 0;
  uint16_t name_id_ = 0;
  uint8_t zz_ = 0;
  uint8_t id_len_ = 0;
  uint8_t id_[6] = {};
  uint8_t wid_len_ = 0;
  uint8_t wid_[6] = {};
  bool has_nn_ovr_ = false;
  uint8_t nn_ovr_ = 0;
  uint16_t interval_ = 60;
  bool master_ = false;
  command_types::Encoding write_encoding_ = command_types::Encoding::simple;

  // FieldArena run holding this command's FieldRef rows (contiguous);
  // 0 rows means no fields and the offset is unused.
  uint16_t fields_offset_ = 0;
  uint8_t fields_count_ = 0;
};

#endif