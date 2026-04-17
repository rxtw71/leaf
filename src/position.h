#pragma once

#include "bitboard.h"
#include "hash.h"
#include "types.h"
#include <cassert>
#include <filesystem>
#include <iostream>
#include <string>
#include <type_traits>
#include <vector>

namespace Leaf {

struct StateInfo {
  Hash key;
  int castlingRights;
  Square enpassant;
  int rule50;
  Piece captured;
};

class Position {
public:
  Position() { states.reserve(256); }

  void clear();
  Hash compute_full_hash();
  void init_castling();
  bool set_fen(const std::string fen);

  // Piece and sq relates functions
  Piece piece_on(Square s) const;
  bool is_empty(Square s) const;
  Bitboard pieces(PieceType pt) const;
  Bitboard pieces(Color c) const;
  Bitboard pieces(Color c, PieceType pt) const;
  template <typename... PieceTypes>
  Bitboard pieces(PieceType pt, PieceTypes... pts) const;
  template <typename... PieceTypes>
  Bitboard pieces(Color c, PieceType pt, PieceTypes... pts) const;
  Bitboard all_pieces() const;

  bool has_non_pawn_material(Color us);

  // States
  Color side_to_move() const;
  int castling_rights() const;
  Square enpassant_square() const;
  Piece last_captured_piece() const;
  int rule_50() const;
  Hash get_key() const;

  Square king_square(Color c) const;
  Bitboard king_bb(Color c) const;

  bool squares_attacked(Bitboard bb, Color by);
  bool squares_attacked(Square s, Color by);
  bool can_capture_ep();

  // castling
  int castling_mask(Square s) const;
  Bitboard king_castling_path(Color c, int side) const;
  bool can_castle(CastlingRights cr) const;
  Square castling_rook_square(CastlingRights cr) const;
  Bitboard between_rook_king(CastlingRights cr) const;
  Bitboard kings_path(CastlingRights cr) const;
  bool castling_allowed(CastlingRights cr);

  void move_piece(Square from, Square to);
  void remove_piece(Square from);
  void place_piece(Piece p, Square to);

  //move type dec...
  bool gives_check(Move& move);
  bool is_capture(Move& move);
  bool is_promotion(Move& move);

  bool is_repetition();

  void do_move(Move &move);
  void undo_move(Move &move);
  void do_null_move(Move move = Move::null());
  void undo_null_move(Move move = Move::null());

  void print();

private:
  Piece board[SQUARE_NB];
  Bitboard piecesByColor[COLOR_NB];
  Bitboard pieceByType[PIECE_TYPE_NB];
  Bitboard allPieces;
  int castlingrightmask[SQUARE_NB];
  Square castlingrooksquare[CASTLING_RIGHT_NB];
  Bitboard betweenkingrook[CASTLING_RIGHT_NB];
  Bitboard kingspath[CASTLING_RIGHT_NB];
  std::vector<StateInfo> states;
  Hash key;
  Color turn;
};

inline Piece Position::piece_on(Square s) const {
  assert(is_ok(s));
  return board[s];
}

inline bool Position::is_empty(Square s) const {
  assert(is_ok(s));
  return board[s] == NO_PIECE;
}

inline Bitboard Position::pieces(PieceType pt) const { return pieceByType[pt]; }

inline Bitboard Position::pieces(Color c) const { return piecesByColor[c]; }

inline Bitboard Position::pieces(Color c, PieceType pt) const {
  return pieces(c) & pieces(pt);
}

template <typename... PieceTypes>
inline Bitboard Position::pieces(PieceType pt, PieceTypes... pts) const {
  return pieces(pt) | pieces(pts...);
}
template <typename... PieceTypes>
inline Bitboard Position::pieces(Color c, PieceType pt,
                                 PieceTypes... pts) const {
  return pieces(c, pt) | pieces(c, pts...);
}

inline Bitboard Position::all_pieces() const { return allPieces; }

inline int Position::castling_rights() const {
  return states.back().castlingRights;
}
inline Square Position::enpassant_square() const {
  return states.back().enpassant;
}
inline Piece Position::last_captured_piece() const {
  return states.back().captured;
}
inline int Position::rule_50() const { return states.back().rule50; }

inline Hash Position::get_key() const { return key;}

inline Color Position::side_to_move() const { return turn; }

inline Square Position::king_square(Color c) const {
  return lsb(pieces(c, KING));
}

inline Bitboard Position::king_bb(Color c) const { return c & pieces(KING); }

inline bool Position::squares_attacked(Square s, Color by) {
  return squares_attacked(square_bb(s), by);
}

inline void Position::move_piece(Square from, Square to) {
  auto p = board[from];
  assert(p != NO_PIECE && color_of(p) == side_to_move());
  board[from] = NO_PIECE;
  board[to] = p;
  pieceByType[type_of(p)] ^= square_bb(from);
  pieceByType[type_of(p)] ^= square_bb(to);
  piecesByColor[color_of(p)] ^= square_bb(from);
  piecesByColor[color_of(p)] ^= square_bb(to);
  allPieces ^= square_bb(from);
  allPieces ^= square_bb(to);
  key ^= piecehash(p, from);
  key ^= piecehash(p, to);
}

inline void Position::remove_piece(Square from) {
  auto p = board[from];
  if (p == NO_PIECE)
    return;
  board[from] = NO_PIECE;
  pieceByType[type_of(p)] ^= square_bb(from);
  piecesByColor[color_of(p)] ^= square_bb(from);
  allPieces ^= square_bb(from);
  key ^= piecehash(p, from);
}

inline void Position::place_piece(Piece p, Square to) {
  board[to] = p;
  pieceByType[type_of(p)] ^= square_bb(to);
  piecesByColor[color_of(p)] ^= square_bb(to);
  allPieces ^= to;
  key ^= piecehash(p, to);
}

// xastling funcruins
inline int Position::castling_mask(Square s) const {
  return castlingrightmask[s];
}

inline bool Position::can_castle(CastlingRights cr) const {
  return castling_rights() & cr;
}

inline Square Position::castling_rook_square(CastlingRights cr) const {
  return castlingrooksquare[cr];
}

inline Bitboard Position::between_rook_king(CastlingRights cr) const {
  return betweenkingrook[cr];
}

inline Bitboard Position::kings_path(CastlingRights cr) const {
  return kingspath[cr];
}

inline bool Position::castling_allowed(CastlingRights cr) {
  if (between_rook_king(cr) & all_pieces())
    return false;

  Bitboard king = kings_path(cr) | king_square(side_to_move());
  if (squares_attacked(king, ~side_to_move()))
    return false;

  return true;
}

inline bool Position::gives_check(Move &move) {
  Color us = side_to_move();
  do_move(move);
  bool check = squares_attacked(king_bb(~us), us);
  undo_move(move);
  return check;
}
inline bool Position::is_capture(Move &move) {
  Bitboard to = square_bb(move.to_sq());
  return to & (pieces(~side_to_move()));
}

inline bool Position::is_promotion(Move &move) {
  return move.type_of() == PROMOTION;
}

inline bool Position::can_capture_ep() {
  Color us = side_to_move();
  Square ep = enpassant_square();

  if (us == WHITE)
    return square_bb(ep) & pawn_attacks_bb<WHITE>(pieces(WHITE, PAWN));
  else 
    return square_bb(ep) & pawn_attacks_bb<BLACK>(pieces(BLACK, PAWN));
}

inline bool Position::is_repetition() {
  Hash key = get_key();
  int count = 0;
  for (auto state : states) {
    if (state.key == key)
      count++;

    if (count >= 2)
      return true;
  }
  return false;
}

inline bool Position::has_non_pawn_material(Color us) {
  return pieces(us, KNIGHT, BISHOP, ROOK, QUEEN);
}

} // namespace Leaf
