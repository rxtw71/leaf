#pragma once

#include "hash.h"
#include "position.h"
#include "random.h"
#include "types.h"
#include <iostream>
#include <string>
#include <vector>
namespace Leaf {

  enum Bound {
    EXACT,
    UPPER_BOUND,
    LOWER_BOUND
  };

  struct TTentry {
    Hash key;
    int depth;
    Value score;
    Move bestmove;
    Bound bound;
  };

  class TranspositionTable {
    std::vector<TTentry> table;
    int MB = 10;
    int size = (1 << 20) * MB;

    public:
    TranspositionTable() {
      table.resize(size);
    }

    inline int index(Hash key) {
      return key & (size - 1);
    }
    inline void clear() {
      for (auto& e : table)
        e.key = 0;
    }
    inline void resize(int mb_) {
      MB = mb_;
      size = (1 << 20) * MB;
      table.resize(size);
    }

    void store(Hash k, int d, Value s, Move best, Bound b);
    bool probe(Hash k, int d, int alpha, int beta, Value& score, Move& best);
    bool probe_move(Hash key, Move &move);
    std::string print_pv(Position p, int Maxdepth);
  };

  struct Killer {
    Move table[256][2];


    void add(int ply, Move move) {
      if (table[ply][0] == move)
        return;

      table[ply][1] = table[ply][0];
      table[ply][0] = move;
    }

    Move probe(int ply, int i) {
      return table[ply][i];
    }

    void clear() {
      for (int i = 0; i < 256; i++) {
        table[i][0] = Move::none();
        table[i][1] = Move::none();
      }
    }
  };

  struct Pv {
    Move table[MAX_PLY][MAX_PLY];
    int lenght[MAX_PLY];

    void clear() {
      for (auto& l : lenght)
        l = 0;
    }

    void add(Move move, int ply) {
      table[ply][0] = move;

      for (int i = 0; i < lenght[ply + 1]; i++) {
        table[ply][i + 1] = table[ply + 1][i];
      }

      lenght[ply] = lenght[ply + 1] + 1;
    }

    std::string get_pv() {
      std::string ppp = "";
      for (int i = 0; i < lenght[0] - 1; i++) {
        ppp += move_to_string(table[0][i]) + " ";
      }
      return ppp;
    }

  };
}
