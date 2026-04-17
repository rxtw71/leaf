#include "tt.h"
#include "position.h"
#include "random.h"
#include <string>

namespace Leaf {
  void TranspositionTable::store(Hash k, int d, Value s, Move best, Bound b) {
    int idx = index(k);
    auto& e = table[idx];
    e.key = k;
    e.depth = d;
    e.score = s;
    e.bestmove = best;
    e.bound = b;
  }
  bool TranspositionTable::probe(Hash k, int d, int alpha, int beta, Value& score, Move& best) {
    auto& e = table[index(k)];
    if (e.key != k)
      return false;
    
    best = e.bestmove;
    if (e.depth >= d) {
      if (e.bound == EXACT) {
        score = e.score;
        return true;
      }
      if (e.bound == LOWER_BOUND && e.score >= beta) {
        score = e.score;
        return true;
      }
      if (e.bound == UPPER_BOUND && e.score <= beta) {
        score = e.score;
        return true;;
      }
    }
    return false;
  }

  bool TranspositionTable::probe_move(Hash key, Move& move) {
    auto& e = table[index(key)];
    if (e.key == key) {
      move = e.bestmove;
      return true;
    }
    return false;
  }

  std::string TranspositionTable::print_pv(Position p, int Maxdepth) {
    Move none = Move::none();
    std::string pv = "";

    for (int i = 0; i < Maxdepth; i++) {
      Move tt;
      if (!probe_move(p.get_key(), tt))
        break;

      if (tt == none)
        break;

      pv +=  square_to_string(tt.from_sq()) + square_to_string(tt.to_sq()) + " ";
      p.do_move(tt);
    }
    return pv;
  }
}
