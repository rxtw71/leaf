#pragma once

#include "position.h"
#include "types.h"
namespace Leaf {
  inline int score_moves(Position& p, Move& m, Move& best, Move tt = Move::none(), Move k1 = Move::none(), Move k2 = Move::none()) {
    int x = 0;
    if (m == tt)
      return 10001;
    if (m == best)
      return 10000;
    if (m == k1)
      x += 650;
    if (m == k2)
      x += 600;
    if (p.is_capture(m)) {
      Value attacker = PieceValue[type_of(p.piece_on(m.from_sq()))];
      Value victm = PieceValue[type_of(p.piece_on(m.to_sq()))];
      x += (1000 + (10 * victm) - attacker);
    }
    if (p.gives_check(m)) {
      x += 700;
    }
    if (p.is_promotion(m))
      x += 900;

    return x;
  }
}
