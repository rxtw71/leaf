#pragma once

#include "types.h"

namespace Leaf {
struct MoveList {
  Move moves[256];
  Move *curr;

  MoveList() : curr(moves) {}

  void push(Move m) { *curr++ = m; }

  Move *begin() { return moves; }
  Move *end() { return curr; }

  int size() const { return curr - moves; }

  void clear() { curr = moves; }
};
} // namespace Leaf
