// SPDX-License-Identifier: GPL-3.0-or-later
#include <catch2/catch_all.hpp>
#include <initializer_list>
#include <vector>

#include "app/field_arena.hpp"

namespace {

FieldArena& arena() { return FieldArena::instance(); }

// Resets the shared arena around each case so tests stay independent.
struct ArenaClean {
  ArenaClean() { arena().reset(); }
  ~ArenaClean() { arena().reset(); }
};

std::vector<uint8_t> marksFor(std::initializer_list<uint16_t> slots) {
  std::vector<uint8_t> marks(FieldArena::markBytes(), 0);
  for (uint16_t slot : slots)
    marks[slot >> 3] |= static_cast<uint8_t>(1u << (slot & 7));
  return marks;
}

}  // namespace

TEST_CASE("FieldArena alloc hands out contiguous runs", "[FieldArena]") {
  ArenaClean clean;
  uint16_t a = 99;
  uint16_t b = 99;

  REQUIRE(arena().alloc(3, a));
  REQUIRE(a == 0);
  REQUIRE(arena().alloc(2, b));
  REQUIRE(b == 3);
  REQUIRE(arena().count() == 5);
  REQUIRE_FALSE(arena().empty());
  REQUIRE_FALSE(arena().full());

  // Zero rows succeed without reserving a slot (fieldless command).
  uint16_t none = 99;
  REQUIRE(arena().alloc(0, none));
  REQUIRE(none == 0);
  REQUIRE(arena().count() == 5);

  // Slots are addressable and hold the written rows.
  arena().at(a + 1).position = 7;
  arena().at(b).name_id = 42;
  REQUIRE(arena().at(1).position == 7);
  REQUIRE(arena().at(3).name_id == 42);
}

TEST_CASE("FieldArena sweep reclaims unmarked slots for reuse",
          "[FieldArena]") {
  ArenaClean clean;
  uint16_t first = 99;
  uint16_t second = 99;
  uint16_t third = 99;
  REQUIRE(arena().alloc(2, first));   // 0..1
  REQUIRE(arena().alloc(2, second));  // 2..3
  REQUIRE(arena().alloc(2, third));   // 4..5
  REQUIRE(arena().count() == 6);

  // Only the middle run is unmarked: it becomes the first fitting hole.
  auto marks = marksFor({0, 1, 4, 5});
  arena().sweep(marks.data(), marks.size());
  REQUIRE(arena().count() == 4);

  uint16_t reused = 99;
  REQUIRE(arena().alloc(2, reused));
  REQUIRE(reused == second);
  REQUIRE(arena().count() == 6);

  // Live data survives a sweep that keeps its marks.
  arena().at(first).position = 9;
  arena().sweep(marks.data(), marks.size());
  arena().sweep(marks.data(), marks.size());
  REQUIRE(arena().at(0).position == 9);
  REQUIRE(arena().count() == 4);
}

TEST_CASE("FieldArena rejects allocation when no run fits", "[FieldArena]") {
  ArenaClean clean;
  uint16_t off = 99;

  REQUIRE(arena().alloc(FieldArena::capacity(), off));
  REQUIRE(off == 0);
  REQUIRE(arena().full());
  REQUIRE(arena().count() == FieldArena::capacity());

  // No free slot left: any further request fails without moving offset.
  REQUIRE_FALSE(arena().alloc(1, off));
  REQUIRE(off == 0);
  REQUIRE_FALSE(arena().alloc(FieldArena::capacity() + 1, off));

  // Full sweep returns the arena to service.
  std::vector<uint8_t> marks(FieldArena::markBytes(), 0);
  arena().sweep(marks.data(), marks.size());
  REQUIRE(arena().count() == 0);
  REQUIRE(arena().alloc(1, off));
  REQUIRE(off == 0);
}

TEST_CASE("FieldArena sweep bounds-checks a truncated marks bitmap",
          "[FieldArena]") {
  ArenaClean clean;
  uint16_t off = 99;
  REQUIRE(arena().alloc(16, off));
  REQUIRE(off == 0);

  // One byte of marks: only slot 0 is preserved, everything past the
  // bitmap is treated as unmarked (and never read past its end).
  uint8_t partial = 0x01;
  arena().sweep(&partial, sizeof(partial));
  REQUIRE(arena().count() == 1);
  REQUIRE(arena().alloc(1, off));
  REQUIRE(off == 1);
}

TEST_CASE("FieldArena reset drops every reservation", "[FieldArena]") {
  ArenaClean clean;
  uint16_t off = 99;
  REQUIRE(arena().alloc(4, off));
  REQUIRE(arena().count() == 4);

  arena().reset();
  REQUIRE(arena().count() == 0);
  REQUIRE(arena().empty());

  REQUIRE(arena().alloc(4, off));
  REQUIRE(off == 0);
}
