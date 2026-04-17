#pragma once

#include "types.h"

namespace Leaf {
  struct Killerr {
    Move table[256][2];


    void add(int ply, Move move) {
      if (table[ply][0] == move)
        return;

      table[ply][1] = table[ply][0];
      table[ply][0] = move;
    }

    void clear() {
      for (int i = 0; i < 256; i++) {
        table[i][0] = Move::none();
        table[i][1] = Move::none();
      }
    }
  };
}
