#pragma once

#include "types.h"
#include "score.h"

namespace Leaf {
  extern Score pst[PIECE_TYPE_NB][SQUARE_NB];
  void init_pst();
}
