// SPDX-License-Identifier: GPL-3.0-or-later
#include <catch2/catch_test_macros.hpp>
#include <string>
#include <thread>
#include <vector>

#include "app/string_pool.hpp"

static void setMark(uint8_t* marks, uint16_t id) {
  marks[(id - 1) >> 3] |= static_cast<uint8_t>(1u << ((id - 1) & 7));
}

// NOTE: StringPool is a process-wide singleton, so this is a single ordered
// test case using unique keys to stay independent of execution order.
TEST_CASE("StringPool interns and looks up strings", "[string_pool]") {
  StringPool& pool = StringPool::instance();
  const uint16_t base = pool.count();

  const uint16_t id1 = pool.intern("__test_key_alpha__");
  const uint16_t id2 = pool.intern("__test_key_beta__");
  REQUIRE(id1 != 0);
  REQUIRE(id2 != 0);
  REQUIRE(id1 != id2);

  // Interning the same string returns the existing id.
  REQUIRE(pool.intern("__test_key_alpha__") == id1);

  REQUIRE(std::string(pool.lookup(id1)) == "__test_key_alpha__");
  REQUIRE(std::string(pool.lookup(id2)) == "__test_key_beta__");
  REQUIRE(pool.count() == static_cast<uint16_t>(base + 2));

  // Empty and out-of-range lookups are safe.
  REQUIRE(pool.intern("") == 0);
  REQUIRE(pool.lookup(0).empty());
}

TEST_CASE("StringPool keeps existing IDs valid when its index capacity is full",
          "[string_pool]") {
  StringPool pool;
  constexpr unsigned capacity = string_pool_max_strings;
  for (unsigned i = 0; i < capacity; ++i) {
    REQUIRE(pool.intern(std::to_string(i)) == i + 1);
  }
  REQUIRE(pool.intern("overflow") == 0);
  REQUIRE(pool.count() == capacity);
  REQUIRE(pool.intern(std::to_string(254)) == 255);
  if (capacity > 255) {
    REQUIRE(pool.intern(std::to_string(255)) == 256);
  } else {
    // Device capacity (255): the pool is full, so a new name is
    // rejected while dedupe above still resolves existing IDs.
    REQUIRE(pool.intern(std::to_string(255)) == 0);
  }
  for (unsigned i = 0; i < capacity; ++i) {
    REQUIRE(pool.lookup(static_cast<uint16_t>(i + 1)) == std::to_string(i));
    REQUIRE(pool.intern(std::to_string(i)) == i + 1);
  }
}

TEST_CASE(
    "StringPool rejects oversized names and preserves entries when bytes run "
    "out",
    "[string_pool]") {
  StringPool pool;
  REQUIRE(pool.intern(std::string(256, 'x')) == 0);
  for (int i = 0; i < 8; ++i)
    REQUIRE(pool.intern(std::string(255, 'a' + i)) != 0);
  REQUIRE(pool.intern("no room") == 0);
  REQUIRE(pool.intern(std::string(255, 'a')) == 1);
  REQUIRE(pool.lookup(1) == std::string(255, 'a'));
}

TEST_CASE("StringPool concurrently interns shared names without duplicate IDs",
          "[string_pool]") {
  StringPool pool;
  std::vector<std::thread> workers;
  for (int i = 0; i < 8; ++i) {
    workers.emplace_back([&] {
      for (int repeat = 0; repeat < 100; ++repeat) {
        for (int key = 0; key < 20; ++key) pool.intern(std::to_string(key));
      }
    });
  }
  for (auto& worker : workers) worker.join();
  REQUIRE(pool.count() == 20);
  for (int key = 0; key < 20; ++key) {
    const auto id = pool.intern(std::to_string(key));
    REQUIRE(id != 0);
    REQUIRE(pool.lookup(id) == std::to_string(key));
  }
}

TEST_CASE("StringPool sweep frees unmarked slots and returns tail bytes",
          "[string_pool]") {
  StringPool pool;
  // Eight 255-byte strings fill the 2048-byte buffer exactly
  // (8 * (255 + 1) == 2048).
  uint16_t ids[8] = {};
  for (unsigned i = 0; i < 8; ++i) {
    ids[i] = pool.intern(std::string(255, static_cast<char>('a' + i)));
    REQUIRE(ids[i] != 0);
  }
  REQUIRE(pool.full());
  REQUIRE(pool.intern("overflow") == 0);

  // Keep only the first string: the freed tail bytes are returned and
  // the id space shrinks over the trailing free slots.
  uint8_t marks[(string_pool_max_strings + 7) / 8] = {};
  setMark(marks, ids[0]);
  const uint16_t gen_before = pool.generation();
  pool.sweep(marks, sizeof(marks));

  REQUIRE(pool.generation() != gen_before);
  REQUIRE(pool.count() == 1);
  REQUIRE(pool.lookup(ids[0]) == std::string(255, 'a'));
  for (unsigned i = 1; i < 8; ++i) REQUIRE(pool.lookup(ids[i]).empty());
  REQUIRE_FALSE(pool.full());
  // The reclaimed tail fits a full-size string again.
  REQUIRE(pool.intern(std::string(255, 'z')) != 0);
}

TEST_CASE("StringPool sweep reuses middle-hole slots but keeps their bytes",
          "[string_pool]") {
  StringPool pool;
  const uint16_t a = pool.intern("alpha");
  const uint16_t b = pool.intern("bravo");
  const uint16_t c = pool.intern("charlie");
  REQUIRE(a == 1);
  REQUIRE(b == 2);
  REQUIRE(c == 3);

  // Free only the middle string: its bytes sit between live strings
  // and stay until reset(), but the slot must become reusable.
  uint8_t marks[(string_pool_max_strings + 7) / 8] = {};
  setMark(marks, a);
  setMark(marks, c);
  pool.sweep(marks, sizeof(marks));

  REQUIRE(pool.lookup(b).empty());
  REQUIRE(pool.lookup(a) == "alpha");
  REQUIRE(pool.lookup(c) == "charlie");
  REQUIRE(pool.count() == 3);  // hole is not at the tail: no trim

  const uint16_t d = pool.intern("delta");
  REQUIRE(d == b);  // the freed slot is handed out again
  REQUIRE(pool.lookup(d) == "delta");
  REQUIRE(pool.count() == 3);

  // reset() reclaims everything, including middle holes.
  pool.reset();
  REQUIRE(pool.count() == 0);
  REQUIRE(pool.lookup(a).empty());
  REQUIRE(pool.intern("alpha") != 0);  // its bytes are available again
}

TEST_CASE("StringPool find never inserts and lookupCurrent checks generations",
          "[string_pool]") {
  StringPool pool;
  uint16_t gen = 12345;
  REQUIRE(pool.find("ghost", &gen) == 0);
  REQUIRE(pool.count() == 0);  // find() must not intern "ghost"
  REQUIRE(gen == pool.generation());

  const uint16_t id = pool.intern("live");
  REQUIRE(id != 0);
  uint16_t live_gen = 0;
  REQUIRE(pool.find("live", &live_gen) == id);
  REQUIRE(pool.lookupCurrent(id, live_gen) == "live");

  // A sweep frees the string: the snapshot no longer resolves.
  uint8_t marks[(string_pool_max_strings + 7) / 8] = {};
  pool.sweep(marks, sizeof(marks));
  REQUIRE(pool.lookupCurrent(id, live_gen).empty());
  REQUIRE(pool.lookup(id).empty());

  // reset() invalidates outstanding snapshots the same way.
  const uint16_t id2 = pool.intern("again");
  uint16_t gen2 = 0;
  REQUIRE(pool.find("again", &gen2) == id2);
  REQUIRE(pool.lookupCurrent(id2, gen2) == "again");
  pool.reset();
  REQUIRE(pool.lookupCurrent(id2, gen2).empty());
}
