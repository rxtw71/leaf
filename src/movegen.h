#pragma once

#include "movelist.h"
#include "position.h"
#include "sort.h"
#include <algorithm>

namespace Leaf {
void generate_psudo_moves(Position &position, MoveList &list);
void legal_filter(Position &position, MoveList &psudo, MoveList &legal);
void generate_quiscience_moves(Position& position, MoveList& list);

inline void sort_moves(Position& p, MoveList& list, Move& best, Move tt = Move::none(), Move k1 = Move::none(), Move k2 = Move::none()) {
  std::sort(list.begin(), list.end(), [&](Move a, Move b) {
    return score_moves(p, a, best, tt, k1, k2) > score_moves(p, b, best, tt, k1, k2);
  });
}
} // namespace Leaf
