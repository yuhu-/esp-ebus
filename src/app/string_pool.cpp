// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/string_pool.hpp"

StringPool& StringPool::instance() {
  static StringPool pool;
  return pool;
}
