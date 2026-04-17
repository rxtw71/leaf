#include "bitboard.h"
#include "random.h"
#include "types.h"
#include <algorithm>
#include <cstdint>
#include <iostream>

namespace Leaf {

uint8_t SquareDistance[SQUARE_NB][SQUARE_NB];

Bitboard LineBB[SQUARE_NB][SQUARE_NB];
Bitboard BetweenBB[SQUARE_NB][SQUARE_NB];
Bitboard PsudoAttacks[PIECE_TYPE_NB][SQUARE_NB];
Bitboard PawnAttacks[COLOR_NB][SQUARE_NB];

alignas(64) Magic Magics[SQUARE_NB][2];

//...
Bitboard RookTable[0x19000];
Bitboard BishopTable[0x1480];

void init_magics(PieceType pt, Bitboard table[], Magic Magics[][2]);

Bitboard safe_destination(Square s, int steps) {
  Square to = Square(s + steps);
  return is_ok(to) && distance(s, to) <= 2 ? square_bb(to) : Bitboard(0);
}

void init() {

  for (Square s1 = a1; s1 <= h8; ++s1) {
    for (Square s2 = a1; s2 <= h8; ++s2) {
      SquareDistance[s1][s2] =
          std::max(distance<File>(s1, s2), distance<Rank>(s1, s2));
    }
  }

  init_magics(BISHOP, BishopTable, Magics);
  init_magics(ROOK, RookTable, Magics);

  for (Square s = a1; s <= h8; ++s) {

    PawnAttacks[WHITE][s] = pawn_attacks_bb<WHITE>(square_bb(s));
    PawnAttacks[BLACK][s] = pawn_attacks_bb<BLACK>(square_bb(s));

    // King moves
    for (int steps : {-9, -8, -7, -1, 1, 7, 8, 9}) {
      PsudoAttacks[KING][s] |= safe_destination(s, steps);
    }

    // Kinght moves
    for (int steps : {-17, -15, -10, -6, 6, 10, 15, 17}) {
      PsudoAttacks[KNIGHT][s] |= safe_destination(s, steps);
    }

    // Queens Empty Moves
    PsudoAttacks[QUEEN][s] = PsudoAttacks[BISHOP][s] = attacks_bb<BISHOP>(s, 0);
    PsudoAttacks[QUEEN][s] |= PsudoAttacks[ROOK][s] = attacks_bb<ROOK>(s, 0);

    for (PieceType pt : {BISHOP, ROOK}) {
      int x = 0;
      for (Square s2 = a1; s2 <= h8; ++s2) {
        x++;

        if (PsudoAttacks[pt][s] & square_bb(s2)) {
          assert(Magics[s][pt - BISHOP].attacks != nullptr);
          LineBB[s][s2] = (attacks_bb(pt, s, 0) & attacks_bb(pt, s2, 0)) |
                          square_bb(s) | square_bb(s2);
          BetweenBB[s][s2] = (attacks_bb(pt, s, square_bb(s2)) &
                              attacks_bb(pt, s2, square_bb(s)));
        }
      }
    }
  }
}

Bitboard sliding_attack(PieceType pt, Square s, Bitboard occupied) {
  Bitboard attacks = 0;
  Direction RookDirections[4] = {NORTH, SOUTH, EAST, WEST};
  Direction BishopDirections[4] = {NORTH_EAST, NORTH_WEST, SOUTH_EAST,
                                   SOUTH_WEST};

  for (Direction d : pt == ROOK ? RookDirections : BishopDirections) {
    Square sq = s;
    while (safe_destination(sq, d)) {
      attacks |= (sq += d);
      if (occupied & sq)
        break;
    }
  }
  return attacks;
}

void init_magics(PieceType pt, Bitboard table[], Magic Magics[][2]) {

  Bitboard occupancy[4096];
  Bitboard reference[4096];
  int size = 0;

  for (Square s = a1; s <= h8; ++s) {

    Magic &magic = Magics[s][pt - BISHOP];
    int epoch[4096] = {};
    int cnt = 0;

    Bitboard edges = ((Rank1BB | Rank8BB) & ~rank_bb(s)) |
                     ((FileABB | FileHBB) & ~file_bb(s));

    magic.mask = sliding_attack(pt, s, 0) & ~edges;
    magic.shift = 64 - popcount(magic.mask);
    magic.attacks =
        (s == a1) ? table : Magics[s - 1][pt - BISHOP].attacks + size;

    size = 0;
    Bitboard b = 0;

    do {
      occupancy[size] = b;
      reference[size] = sliding_attack(pt, s, b);
      size++;
      b = (b - magic.mask) & magic.mask;
    } while (b);

    PRNG rng(1070372);
    Bitboard candidate;

    while (true) {
      candidate = rng.sparse_rand<Bitboard>();
      cnt++;
      bool fail = false;

      for (int i = 0; i < size; i++) {
        int idx = ((occupancy[i] & magic.mask) * candidate) >> magic.shift;
        assert(idx < 4096);

        if (epoch[idx] < cnt) {
          epoch[idx] = cnt;
          magic.attacks[idx] = reference[i];
        } else if (magic.attacks[idx] != reference[i]) {
          fail = true;
          break;
        }
      }

      if (!fail)
        break;
    }
    magic.magic = candidate;
  }
}

} // namespace Leaf
