#pragma once

#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <new>
#include <type_traits>
namespace Leaf {

using Value = int;
using Bitboard = uint64_t;

// Color Type
enum Color { WHITE, BLACK, COLOR_NB };

// Pieces and Types
enum PieceType {
  NO_PIECE_TYPE,
  PAWN,
  KNIGHT,
  BISHOP,
  ROOK,
  QUEEN,
  KING,
  ALL_PIECES = 0,
  PIECE_TYPE_NB = 8
};

enum Piece {
  NO_PIECE,
  W_PAWN,
  W_KNIGHT,
  W_BISHOP,
  W_ROOK,
  W_QUEEN,
  W_KING,
  B_PAWN = PAWN + 8,
  B_KNIGHT,
  B_BISHOP,
  B_ROOK,
  B_QUEEN,
  B_KING,
  PIECE_NB = 16
};

enum Square : int {
  a1,
  b1,
  c1,
  d1,
  e1,
  f1,
  g1,
  h1,
  a2,
  b2,
  c2,
  d2,
  e2,
  f2,
  g2,
  h2,
  a3,
  b3,
  c3,
  d3,
  e3,
  f3,
  g3,
  h3,
  a4,
  b4,
  c4,
  d4,
  e4,
  f4,
  g4,
  h4,
  a5,
  b5,
  c5,
  d5,
  e5,
  f5,
  g5,
  h5,
  a6,
  b6,
  c6,
  d6,
  e6,
  f6,
  g6,
  h6,
  a7,
  b7,
  c7,
  d7,
  e7,
  f7,
  g7,
  h7,
  a8,
  b8,
  c8,
  d8,
  e8,
  f8,
  g8,
  h8,
  NoSq = -1,
  SQUARE_NB = 64
};

enum CastlingRights : int {
  NO_CASTLING,
  WHITE_OO,
  WHITE_OOO = WHITE_OO << 1,
  BLACK_OO = WHITE_OO << 2,
  BLACK_OOO = WHITE_OO << 3,

  KING_SIDE = WHITE_OO | BLACK_OO,
  QUEEN_SIDE = WHITE_OOO | BLACK_OOO,
  WHITE_CASTLING = WHITE_OO | WHITE_OOO,
  BLACK_CASTLING = BLACK_OO | BLACK_OOO,
  ANY_CASTLING = WHITE_CASTLING | BLACK_CASTLING,

  CASTLING_RIGHT_NB = 16
};

enum Direction : int {
  NORTH = 8,
  EAST = 1,
  SOUTH = -NORTH,
  WEST = -EAST,

  NORTH_EAST = NORTH + EAST,
  NORTH_WEST = NORTH + WEST,
  SOUTH_EAST = SOUTH + EAST,
  SOUTH_WEST = SOUTH + WEST
};

enum File : int {
  FILE_A,
  FILE_B,
  FILE_C,
  FILE_D,
  FILE_E,
  FILE_F,
  FILE_G,
  FILE_H,
  FILE_NB
};

enum Rank : int {
  RANK_1,
  RANK_2,
  RANK_3,
  RANK_4,
  RANK_5,
  RANK_6,
  RANK_7,
  RANK_8,
  RANK_NB
};

constexpr int MAX_PLY = 256;

constexpr Value VALUE_ZERO = 0;
constexpr Value VALUE_DRAW = 0;
constexpr Value VALUE_NONE = 32002;
constexpr Value VALUE_INFINITE = 32001;

constexpr Value VALUE_MATE = 32000;

constexpr Value PawnValue = 100;
constexpr Value KnightValue = 300;
constexpr Value BishopValue = 300;
constexpr Value RookValue = 500;
constexpr Value QueenValue = 900;

constexpr Value PieceValue[PIECE_TYPE_NB] = {
    VALUE_ZERO, PawnValue,  KnightValue, BishopValue,
    RookValue,  QueenValue, VALUE_ZERO};

#define ENABLE_INCR_OPERATIONS_ON(T)                                           \
  inline T &operator++(T &d) { return d = T(int(d) + int(1)); }                \
  inline T &operator--(T &d) { return d = T(int(d) - int(1)); }

ENABLE_INCR_OPERATIONS_ON(PieceType)
ENABLE_INCR_OPERATIONS_ON(Square)
ENABLE_INCR_OPERATIONS_ON(File)
ENABLE_INCR_OPERATIONS_ON(Rank)

#undef ENABLE_INCR_OPERATIONS_ON

//checkmate relative_rank
inline bool is_mate_score(int score) {
  if (score < 0)
    score = score * -1;
  return score > VALUE_MATE - 256;
}
inline int mate_in(int score) {
  if (score > 0)
    return (VALUE_MATE - score + 1)/ 2;
  else
    return -(VALUE_MATE + score + 1)/ 2;
}

constexpr Direction operator+(Direction d1, Direction d2) {
  return Direction(int(d1) + int(d2));
}

constexpr Direction operator*(int i, Direction d) {
  return Direction(i * int(d));
}

// Add Square and Direction
inline constexpr Square operator+(Square s, Direction d) {
  return Square(int(s) + int(d));
}
inline constexpr Square operator-(Square s, Direction d) {
  return Square(int(s) - int(d));
}
inline constexpr Square operator+(Direction d, Square s) { return s = s + d; }
inline constexpr Square operator-(Direction d, Square s) { return s = s - d; }
inline Square &operator+=(Square &s, Direction d) { return s = s + d; }
inline Square &operator-=(Square &s, Direction d) { return s = s - d; }

// cr
inline CastlingRights operator|(CastlingRights a, CastlingRights b) {
  return CastlingRights(int(a) | int(b));
}

inline CastlingRights &operator|=(CastlingRights &a, CastlingRights b) {
  return a = a | b;
}

inline CastlingRights operator&(CastlingRights a, CastlingRights b) {
  return CastlingRights(int(a) & int(b));
}

inline CastlingRights &operator&=(CastlingRights &a, CastlingRights b) {
  return a = a & b;
}

// toggle color
inline Color operator~(Color c) { return Color(c ^ 1); }

// Swap Rank
inline constexpr Square flip_rank(Square s) { return Square(s ^ a8); }

// Swap File
inline constexpr Square flip_file(Square s) { return Square(s ^ h1); }

// Swap Piece Color
constexpr Piece operator~(Piece p) { return Piece(p ^ 8); }

//constexpr Value mate_in(int ply) { return VALUE_MATE - ply; }
constexpr Value mated_in(int ply) { return -VALUE_MATE + ply; }

constexpr Square make_square(File f, Rank r) { return Square((r << 3) + f); }

constexpr Piece make_piece(Color c, PieceType pt) {
  return Piece((c << 3) + pt);
}

constexpr PieceType type_of(Piece p) { return PieceType(p & 7); }

constexpr Color color_of(Piece p) {
  assert(p != NO_PIECE);
  return Color(p >> 3);
}

constexpr bool is_ok(Square s) { return s >= a1 && s <= h8; }

constexpr File file_of(Square s) { return File(s & 7); }

constexpr Rank rank_of(Square s) { return Rank(s >> 3); }

constexpr Square relative_square(Color c, Square s) {
  return Square(s ^ (c * 56));
}

constexpr Rank relative_rank(Color c, Rank r) { return Rank(r ^ (c * 7)); }

constexpr Rank relative_rank(Color c, Square s) {
  return relative_rank(c, rank_of(s));
}

constexpr Direction pawn_push(Color c) { return c == WHITE ? NORTH : SOUTH; }

enum MoveType {
  NORMAL,
  PROMOTION = 1 << 14,
  ENPASSANT = 2 << 14,
  CASTLING = 3 << 14
};

class Move {
public:
  Move() = default;

  constexpr explicit Move(uint16_t d) : data(d) {}

  constexpr Move(Square from, Square to) : data((from << 6) + to) {}

  template <MoveType T>
  static constexpr Move make(Square from, Square to, PieceType pt = KNIGHT) {
    return Move(T + ((pt - KNIGHT) << 12) + (from << 6) + to);
  }

  constexpr Square from_sq() {
    assert(is_ok());
    return Square((data >> 6) & 0x3F);
  }

  constexpr Square to_sq() {
    assert(is_ok());
    return Square(data & 0x3F);
  }

  constexpr int from_to() { return data & 0xFFF; }

  constexpr MoveType type_of() { return MoveType(data & (3 << 14)); }

  constexpr PieceType promotion_type() {
    return PieceType(((data >> 12) & 3) + KNIGHT);
  }

  constexpr bool is_ok() { return null().data != data && none().data != data; }
  static constexpr Move null() { return Move(65); }
  static constexpr Move none() { return Move(0); }
  constexpr uint16_t raw() { return data; }

  constexpr bool operator==(Move &m) { return data == m.data; }
  constexpr bool operator!=(Move &m) { return data != m.data; }

private:
  uint16_t data;
};

} // namespace Leaf
