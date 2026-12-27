// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/field_arena.hpp"

FieldArena& FieldArena::instance() {
  static FieldArena arena;
  return arena;
}
