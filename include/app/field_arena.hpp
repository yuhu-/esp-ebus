// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#if defined(EBUS_INTERNAL)

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "app/field_ref.hpp"

#ifndef EBUS_FIELD_ARENA_CAPACITY
inline constexpr size_t field_arena_capacity = 512;
#else
inline constexpr size_t field_arena_capacity = EBUS_FIELD_ARENA_CAPACITY;
#endif

// Contiguous slot arena for every command's FieldRef rows: a Command
// stores only an (offset, count) pair instead of an inline vector, so
// the fixed per-command cost drops from a full max_fields vector to a
// few bytes while the shared arena grows with actual field usage.
//
// Live slots never move: sweep() only clears mark bits, so a field view
// handed out for one command stays valid while other commands come and
// go (alloc() only writes slots no command references yet). Freed slots
// are reused by the next alloc() of a fitting run - equal-size slots
// cannot fragment. alloc()/sweep()/reset() run on the command-mutation
// path (serialized by CommandManager's mutex); slot reads are lock-free.
// A parsed row must be inserted without an intervening sweep (the
// loaders call insertCommand(Command::fromJson(...)) in one expression):
// a sweep in between sees the in-flight command nowhere and reclaims
// its row - the same window the StringPool has for in-flight ids.
class FieldArena {
 public:
  static FieldArena& instance();

  static constexpr size_t capacity() { return capacity_; }
  // Bitmap size sweep() marks arrive in (one bit per slot).
  static constexpr size_t markBytes() { return mark_bytes_; }

  // Reserves a contiguous run of count slots; returns the run start in
  // offset_out. False when no fitting run exists (arena full) - the
  // caller must reject the command instead of storing a truncated row.
  bool alloc(size_t count, uint16_t& offset_out) {
    if (count == 0) {
      offset_out = 0;
      return true;
    }
    if (count > capacity_) return false;
    size_t run = 0;
    for (size_t i = 0; i < capacity_; ++i) {
      if (used(i)) {
        run = 0;
        continue;
      }
      if (++run == count) {
        const size_t start = i + 1 - count;
        for (size_t k = start; k <= i; ++k) setUsed(k);
        offset_out = static_cast<uint16_t>(start);
        return true;
      }
    }
    return false;
  }

  // Frees every slot whose mark bit is clear. Callers derive the marks
  // from live commands after each mutation, so slots orphaned by a
  // rejected or replaced insert are reclaimed without explicit frees.
  void sweep(const uint8_t* marks, size_t marks_len) {
    for (size_t i = 0; i < capacity_; ++i) {
      if (used(i) && !marked(marks, marks_len, i)) clearUsed(i);
    }
  }

  // Drops every mark; the next CommandManager sweep re-marks the slots
  // still owned by live commands (their data is untouched).
  void reset() { std::memset(used_bits_, 0, sizeof(used_bits_)); }

  const command_types::FieldRef& at(uint16_t index) const {
    return slots_[index];
  }
  command_types::FieldRef& at(uint16_t index) { return slots_[index]; }

  // Number of reserved slots (0..capacity()).
  size_t count() const {
    size_t n = 0;
    for (size_t i = 0; i < capacity_; ++i) n += used(i) ? 1 : 0;
    return n;
  }
  bool empty() const { return count() == 0; }
  // True when no slot is free (alloc(1) would fail).
  bool full() const { return count() == capacity_; }

 private:
  FieldArena() = default;

  static bool marked(const uint8_t* marks, size_t marks_len, size_t i) {
    return i / 8 < marks_len && ((marks[i / 8] >> (i % 8)) & 1) != 0;
  }
  bool used(size_t i) const {
    return ((used_bits_[i / 8] >> (i % 8)) & 1) != 0;
  }
  void setUsed(size_t i) {
    used_bits_[i / 8] |= static_cast<uint8_t>(1u << (i % 8));
  }
  void clearUsed(size_t i) {
    used_bits_[i / 8] &= static_cast<uint8_t>(~(1u << (i % 8)));
  }

  static constexpr size_t capacity_ = field_arena_capacity;
  static constexpr size_t mark_bytes_ = (capacity_ + 7) / 8;
  command_types::FieldRef slots_[capacity_] = {};
  uint8_t used_bits_[mark_bytes_] = {};
};

#endif
