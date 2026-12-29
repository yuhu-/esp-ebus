// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <cstdint>
#include <cstring>
#include <limits>
#include <mutex>
#include <string_view>

#ifndef EBUS_STRING_POOL_BUFFER_SIZE
inline constexpr size_t string_pool_buffer_size = 2048;
#else
inline constexpr size_t string_pool_buffer_size = EBUS_STRING_POOL_BUFFER_SIZE;
#endif

#ifndef EBUS_STRING_POOL_MAX_STRINGS
inline constexpr size_t string_pool_max_strings = 255;
#else
inline constexpr size_t string_pool_max_strings = EBUS_STRING_POOL_MAX_STRINGS;
#endif

// Interning pool for command strings. While a string is live the buffer
// never moves, so string_views handed out by lookup() stay valid until
// that string is freed (its last owning command removed, or reset()).
// Consumers that block across possible removals (queues, network I/O)
// must copy the bytes; queue holders track generation() instead.
class StringPool {
 public:
  static StringPool& instance();

  // Existing id for str, or 0 when absent; never inserts. With
  // generation_out, also snapshots the pool generation so a sweep
  // between this call and a later lookup() can be detected (a matching
  // generation guarantees the id is still valid).
  uint16_t find(std::string_view str,
                uint16_t* generation_out = nullptr) const {
    if (str.empty()) return 0;
    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_out != nullptr) *generation_out = generation_;
    return findLocked(str);
  }

  // Existing id for str, or 0 when absent; appends when str is new and
  // the pool has room, reusing a slot freed by sweep() before growing
  // the id space. Empty strings return 0 ("absent"), so callers must
  // treat 0 with non-empty input as failure: the pool is full.
  uint16_t intern(std::string_view str) {
    if (str.empty() || str.size() > 255) return 0;
    std::lock_guard<std::mutex> lock(mutex_);

    uint16_t id = findLocked(str);
    if (id != 0) return id;

    uint16_t slot = count_;
    for (uint16_t i = 0; i < count_; i++) {
      if (!used(i)) {
        slot = i;
        break;
      }
    }
    if (slot >= max_strings_ || buffer_offset_ + str.size() + 1 > buffer_size_)
      return 0;

    std::memcpy(buffer_ + buffer_offset_, str.data(), str.size());
    buffer_[buffer_offset_ + str.size()] = '\0';
    offsets_[slot] = buffer_offset_;
    lengths_[slot] = static_cast<uint8_t>(str.size());
    buffer_offset_ += str.size() + 1;
    setUsed(slot);
    if (slot == count_) count_++;
    return static_cast<uint16_t>(slot + 1);
  }

  std::string_view lookup(uint16_t id) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (id == 0 || id > count_ || !used(id - 1)) return {};
    return std::string_view(buffer_ + offsets_[id - 1], lengths_[id - 1]);
  }

  // View for id only if the pool is unchanged since expected_gen (the
  // snapshot from find()) and id is still live; {} otherwise. A matching
  // generation guarantees validity, so queue holders get an atomic
  // check-and-read with no window for a concurrent sweep.
  std::string_view lookupCurrent(uint16_t id, uint16_t expected_gen) const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (generation_ != expected_gen || id == 0 || id > count_ || !used(id - 1))
      return {};
    return std::string_view(buffer_ + offsets_[id - 1], lengths_[id - 1]);
  }

  uint16_t count() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return count_;
  }

  // Frees every used slot whose bit is clear in marks (bit i = id i+1),
  // returns the bytes of freed slots at the buffer tail, and shrinks the
  // id space over trailing free slots. Holes in the middle keep their
  // bytes until reset() (their slots are still reused by intern()).
  // Bumps generation whenever a slot was freed, so queued holders of a
  // swept id detect the change before lookup().
  void sweep(const uint8_t* marks, size_t marks_len) {
    std::lock_guard<std::mutex> lock(mutex_);
    bool freed = false;
    for (uint16_t i = 0; i < count_; i++) {
      if (used(i) && !marked(marks, marks_len, i)) {
        clearUsed(i);
        freed = true;
      }
    }
    if (!freed) return;
    // Walk the tail inward: a free slot owns the tail when its byte
    // range ends at buffer_offset_ (lengths exclude the NUL). Ranges of
    // already-trimmed slots end past buffer_offset_, so they never
    // rematch and the loop terminates.
    for (bool trimmed = true; trimmed;) {
      trimmed = false;
      for (uint16_t i = 0; i < count_; i++) {
        if (!used(i) && offsets_[i] + lengths_[i] + 1 == buffer_offset_) {
          buffer_offset_ = offsets_[i];
          trimmed = true;
          break;
        }
      }
    }
    while (count_ > 0 && !used(count_ - 1)) count_--;
    generation_++;
  }

  // Drops every string; all ids and outstanding views become invalid.
  void reset() {
    std::lock_guard<std::mutex> lock(mutex_);
    std::memset(used_bits_, 0, sizeof(used_bits_));
    count_ = 0;
    buffer_offset_ = 0;
    generation_++;
  }

  uint16_t generation() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return generation_;
  }

  // True when intern() cannot take the shortest possible new string.
  bool full() const {
    std::lock_guard<std::mutex> lock(mutex_);
    if (buffer_offset_ + 2 > buffer_size_) return true;
    if (count_ < max_strings_) return false;
    for (uint16_t i = 0; i < count_; i++) {
      if (!used(i)) return false;
    }
    return true;
  }

  // True when intern() would accept a NEW string of this exact byte
  // length (no mutation). Used by validation dry-runs that must not
  // grow the pool before the caller commits to the insert.
  bool hasRoomFor(size_t len) const {
    if (len == 0 || len > 255) return false;
    std::lock_guard<std::mutex> lock(mutex_);
    uint16_t slot = count_;
    for (uint16_t i = 0; i < count_; i++) {
      if (!used(i)) {
        slot = i;
        break;
      }
    }
    if (slot >= max_strings_) return false;
    return buffer_offset_ + len + 1 <= buffer_size_;
  }

 private:
  static constexpr size_t max_strings_ = string_pool_max_strings;
  static constexpr size_t buffer_size_ = string_pool_buffer_size;
  static constexpr size_t slot_words_ = (max_strings_ + 7) / 8;
  static_assert(max_strings_ > 0 &&
                    max_strings_ <= std::numeric_limits<uint16_t>::max(),
                "StringPool IDs support between 1 and 65535 strings.");
  static_assert(buffer_size_ > 0 &&
                    buffer_size_ <= std::numeric_limits<uint16_t>::max(),
                "StringPool buffer size must fit in its 16-bit offsets.");

  uint16_t findLocked(std::string_view str) const {
    for (uint16_t i = 0; i < count_; i++) {
      if (used(i) && lengths_[i] == str.size() &&
          std::memcmp(buffer_ + offsets_[i], str.data(), str.size()) == 0) {
        return static_cast<uint16_t>(i + 1);
      }
    }
    return 0;
  }

  bool used(uint16_t idx) const {
    return (used_bits_[idx >> 3] & static_cast<uint8_t>(1u << (idx & 7))) != 0;
  }

  void setUsed(uint16_t idx) {
    used_bits_[idx >> 3] |= static_cast<uint8_t>(1u << (idx & 7));
  }

  void clearUsed(uint16_t idx) {
    used_bits_[idx >> 3] &= static_cast<uint8_t>(~(1u << (idx & 7)));
  }

  static bool marked(const uint8_t* marks, size_t marks_len, uint16_t idx) {
    const size_t word = idx >> 3;
    return word < marks_len && ((marks[word] >> (idx & 7)) & 1u) != 0;
  }

  mutable std::mutex mutex_;
  char buffer_[buffer_size_]{};
  uint16_t offsets_[max_strings_]{};
  uint8_t lengths_[max_strings_]{};
  uint8_t used_bits_[slot_words_]{};
  uint16_t count_ = 0;
  uint16_t buffer_offset_ = 0;
  uint16_t generation_ = 0;
};
