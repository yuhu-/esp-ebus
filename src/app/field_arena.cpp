// SPDX-License-Identifier: GPL-3.0-or-later
#if defined(EBUS_INTERNAL)
#include "app/field_arena.hpp"

FieldArena& FieldArena::instance() {
  static FieldArena arena;
  return arena;
}

#endif
