#pragma once

#include "types.h"
#include <cassert>
#include <cstdint>
#include <cstdlib>

namespace Leaf {

void init();
Bitboard sliding_attack(PieceType pt, Square s, Bitboard occupied);

constexpr Bitboard FileABB = 0x0101010101010101ULL;
constexpr Bitboard FileBBB = FileABB << 1;
constexpr Bitboard FileCBB = FileABB << 2;
constexpr Bitboard FileDBB = FileABB << 3;
constexpr Bitboard FileEBB = FileABB << 4;
constexpr Bitboard FileFBB = FileABB << 5;
constexpr Bitboard FileGBB = FileABB << 6;
constexpr Bitboard FileHBB = FileABB << 7;

constexpr Bitboard Rank1BB = 0xFF;
constexpr Bitboard Rank2BB = Rank1BB << (8 * 1);
constexpr Bitboard Rank3BB = Rank1BB << (8 * 2);
constexpr Bitboard Rank4BB = Rank1BB << (8 * 3);
constexpr Bitboard Rank5BB = Rank1BB << (8 * 4);
constexpr Bitboard Rank6BB = Rank1BB << (8 * 5);
constexpr Bitboard Rank7BB = Rank1BB << (8 * 6);
constexpr Bitboard Rank8BB = Rank1BB << (8 * 7);

extern uint8_t SquareDistance[SQUARE_NB][SQUARE_NB];

extern Bitboard BetweenBB[SQUARE_NB][SQUARE_NB];
extern Bitboard LineBB[SQUARE_NB][SQUARE_NB];
extern Bitboard PsudoAttacks[PIECE_TYPE_NB][SQUARE_NB];
extern Bitboard PawnAttacks[COLOR_NB][SQUARE_NB];

struct Magic {
  Bitboard mask;
  Bitboard *attacks;
  Bitboard magic;
  unsigned shift;

  unsigned Index(Bitboard occupied) {
    return unsigned(((occupied & mask) * magic) >> shift);
  }

  Bitboard attack_bb(Bitboard occupied) { return attacks[Index(occupied)]; }
};

extern Magic Magics[SQUARE_NB][COLOR_NB];

constexpr Bitboard square_bb(Square s) {
  assert(s >= a1 || s <= h8);
  return 1ULL << s;
}

inline Bitboard operator&(Bitboard b, Square s) { return b & square_bb(s); }
inline Bitboard operator|(Bitboard b, Square s) { return b | square_bb(s); }
inline Bitboard operator^(Bitboard b, Square s) { return b ^ square_bb(s); }
inline Bitboard &operator|=(Bitboard &b, Square s) { return b |= square_bb(s); }
inline Bitboard &operator^=(Bitboard &b, Square s) { return b ^= square_bb(s); }

inline Bitboard operator&(Square s, Bitboard b) { return b & s; }
inline Bitboard operator|(Square s, Bitboard b) { return b | s; }
inline Bitboard operator^(Square s, Bitboard b) { return b ^ s; }

inline Bitboard operator|(Square s1, Square s2) { return square_bb(s1) | s2; }

constexpr Bitboard rank_bb(Rank r) { return Rank1BB << (8 * r); }
constexpr Bitboard rank_bb(Square s) { return rank_bb(rank_of(s)); }
constexpr Bitboard file_bb(File f) { return FileABB << f; }
constexpr Bitboard file_bb(Square s) { return file_bb(file_of(s)); }

constexpr Bitboard adjacent_file_bb(File f) {
  Bitboard left = (f > FILE_A) ? file_bb(File(f - 1)) : 0;
  Bitboard right = (f < FILE_H) ? file_bb(File(f + 1)) : 0;
  return left | right;
}

template <Direction D> constexpr Bitboard shift(Bitboard b) {
  return D == NORTH           ? b << 8
         : D == SOUTH         ? b >> 8
         : D == NORTH + NORTH ? b << 16
         : D == SOUTH + SOUTH ? b >> 16
         : D == EAST          ? (b & ~FileHBB) << 1
         : D == WEST          ? (b & ~FileABB) >> 1
         : D == NORTH_EAST    ? (b & ~FileHBB) << 9
         : D == NORTH_WEST    ? (b & ~FileABB) << 7
         : D == SOUTH_EAST    ? (b & ~FileHBB) >> 7
         : D == SOUTH_WEST    ? (b & ~FileABB) >> 9
                              : 0;
}

// etc
inline Bitboard line_bb(Square s1, Square s2) {
  assert(is_ok(s1) && is_ok(s2));
  return LineBB[s1][s2];
}

inline Bitboard between_bb(Square s1, Square s2) {
  assert(is_ok(s1) && is_ok(s2));
  return BetweenBB[s1][s2];
}

inline bool aligned(Square s1, Square s2, Square s3) {
  assert(is_ok(s3));
  return line_bb(s1, s2) & s3;
}

template <typename T = Square> inline int distance(Square x, Square y);

template <> inline int distance<Rank>(Square x, Square y) {
  return std::abs(rank_of(x) - rank_of(y));
}

template <> inline int distance<File>(Square x, Square y) {
  return std::abs(file_of(x) - file_of(y));
}

template <> inline int distance<Square>(Square x, Square y) {
  return SquareDistance[x][y];
}

inline int edge_distance(File f) { return std::min(f, File(FILE_H - f)); }

// Pawn Attacks
template <Color c> constexpr Bitboard pawn_attacks_bb(Bitboard bb) {
  return c == WHITE ? shift<NORTH_EAST>(bb) | shift<NORTH_WEST>(bb)
                    : shift<SOUTH_EAST>(bb) | shift<SOUTH_WEST>(bb);
}

inline Bitboard pawn_attacks_bb(Color c, Square s) {
  assert(is_ok(s));
  return PawnAttacks[c][s];
}

// Piece attacks
template <PieceType pt> inline Bitboard attacks_bb(Square s) {
  assert(pt != PAWN && is_ok(s));
  return PsudoAttacks[pt][s];
}

template <PieceType pt>
inline Bitboard attacks_bb(Square s, Bitboard occupied) {
  assert(pt != PAWN && is_ok(s));

  switch (pt) {

  case BISHOP:
  case ROOK:
    return Magics[s][pt - BISHOP].attack_bb(occupied);

  case QUEEN:
    return Magics[s][0].attack_bb(occupied) | Magics[s][1].attack_bb(occupied);
  default:
    return PsudoAttacks[pt][s];
  }
}

inline Bitboard attacks_bb(PieceType pt, Square s, Bitboard occupied) {
  assert(pt != PAWN && is_ok(s));

  switch (pt) {
  case BISHOP:
    return Magics[s][0].attack_bb(occupied);
  case ROOK:
    return Magics[s][1].attack_bb(occupied);
  case QUEEN:
    return attacks_bb<BISHOP>(s, occupied) | attacks_bb<ROOK>(s, occupied);
  default:
    return PsudoAttacks[pt][s];
  }
}

// etc
inline int popcount(Bitboard b) {
  assert(b);
  return __builtin_popcountll(b);
}

inline Square lsb(Bitboard b) {
  assert(b);
  return Square(__builtin_ctzll(b));
}

inline Square msb(Bitboard b) {
  assert(b);
  return Square(__builtin_clzll(b));
}

inline Bitboard lsb_bb(Bitboard b) {
  assert(b);
  return b & -b;
}

inline Square pop_lsb(Bitboard &b) {
  assert(b);
  const Square s = lsb(b);
  b &= b - 1;
  return s;
}

} // namespace Leaf
