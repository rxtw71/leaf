#pragma once

#include "bitboard.h"
#include "types.h"
#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>

namespace Leaf {

class PRNG {

  uint64_t s;

  uint64_t rand64() {
    s ^= s >> 12, s ^= s << 25, s ^= s >> 27;
    return s * 2685821657736338717ULL;
  }

public:
  PRNG(uint64_t seed) : s(seed) { assert(seed); }

  template <typename T> T rand() { return T(rand64()); }

  template <typename T> T sparse_rand() {
    return T(rand64() & rand64() & rand64());
  }
};

inline Square string_to_square(const std::string &s) {
  File f = File(s[0] - 'a');
  Rank r = Rank(s[1] - '1');
  return make_square(f, r);
}

inline std::string square_to_string(Square s) {
  char file = 'a' + (s % 8);
  char rank = '1' + (s / 8);
  return std::string() + file + rank;
}

inline Piece char_to_piece(char c) {
  switch (c) {
  case 'P':
    return W_PAWN;
  case 'N':
    return W_KNIGHT;
  case 'B':
    return W_BISHOP;
  case 'R':
    return W_ROOK;
  case 'Q':
    return W_QUEEN;
  case 'K':
    return W_KING;

  case 'p':
    return B_PAWN;
  case 'n':
    return B_KNIGHT;
  case 'b':
    return B_BISHOP;
  case 'r':
    return B_ROOK;
  case 'q':
    return B_QUEEN;
  case 'k':
    return B_KING;

  default:
    return NO_PIECE;
  }
}

inline void test_magics_bruteforce(PieceType pt) {
  for (Square s = a1; s <= h8; ++s) {

    Magic &m = Magics[s][pt - BISHOP];
    int bits = popcount(m.mask);
    int total = 1 << bits;

    for (int i = 0; i < total; ++i) {

      // Generate occupancy subset from index
      Bitboard occ = 0;
      Bitboard mask = m.mask;
      int bitIndex = 0;

      while (mask) {
        Square sq = pop_lsb(mask);
        if (i & (1 << bitIndex))
          occ |= square_bb(sq);
        bitIndex++;
      }

      // Compare
      Bitboard magicAttack = attacks_bb(pt, s, occ);
      Bitboard realAttack = sliding_attack(pt, s, occ);

      if (magicAttack != realAttack) {
        std::cout << "❌ Magic ERROR\n";
        std::cout << "Square: " << int(s) << "\n";

        return;
      }
    }
  }

  std::cout << "✅ All magics correct!\n";
}

inline void print_move(Move& move) {
  std::string msg = "";
  if (move.type_of() == PROMOTION)
    msg += "Promotion: ";
  else if (move.type_of() == CASTLING)
    msg += "Castling: ";
  else if (move.type_of() == ENPASSANT)
    msg += "Enpassant: ";
  else
    msg += "Normal: ";

  msg += square_to_string(move.from_sq()) + " " + square_to_string(move.to_sq());
  std::cout << msg << std::endl;

}

inline std::string move_to_string(Move& move) {
  std::string m = "";
  m += square_to_string(move.from_sq()) + square_to_string(move.to_sq());

  if (move.type_of() == PROMOTION) {
    if (move.promotion_type() == QUEEN)
      m += "q";
    if (move.promotion_type() == ROOK)
      m += "r";
    if (move.promotion_type() == BISHOP)
      m += "b";
    if (move.promotion_type() == KNIGHT)
      m += "n";
  }
  return m;
}

} // namespace Leaf
