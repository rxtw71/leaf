#include "movegen.h"
#include "bitboard.h"
#include "position.h"
#include "types.h"

namespace Leaf {

// decs

void generate_psudo_moves(Position &position, MoveList &list) {
  Color us = position.side_to_move();
  Color them = ~us;
  Bitboard occupancy = position.all_pieces();

  Bitboard pieces = position.pieces(us, KNIGHT, BISHOP, ROOK, QUEEN, KING);

  while (pieces) {
    Square from = pop_lsb(pieces);
    Piece p = position.piece_on(from);
    Bitboard attacksbb = attacks_bb(type_of(p), from, occupancy);
    attacksbb &= ~position.pieces(us);

    while (attacksbb) {
      Square to = pop_lsb(attacksbb);
      Move move(from, to);
      list.push(move);
    }
  }

  Bitboard pawns = position.pieces(us, PAWN);

  while (pawns) {
    Square from = pop_lsb(pawns);

    Bitboard pawnatks = PawnAttacks[us][from];
    Bitboard ep = 0;
    if (position.enpassant_square() != NoSq)
      ep = square_bb(position.enpassant_square());
    pawnatks &= (position.pieces(them) | ep);

    while (pawnatks) {
      Square to = pop_lsb(pawnatks);

      if (to == position.enpassant_square()) {
        list.push(Move::make<ENPASSANT>(from, to));
      } else if ((us == WHITE && rank_of(to) == RANK_8) ||
                 (us == BLACK && rank_of(to) == RANK_1)) {
        list.push(Move::make<PROMOTION>(from, to, QUEEN));
        list.push(Move::make<PROMOTION>(from, to, ROOK));
        list.push(Move::make<PROMOTION>(from, to, KNIGHT));
        list.push(Move::make<PROMOTION>(from, to, BISHOP));
      } else {
        list.push(Move(from, to));
      }
    }

    Square onepush = Square(from + ((us == WHITE) ? NORTH : SOUTH));
    if (position.is_empty(onepush)) {
      if ((us == WHITE && rank_of(from) == RANK_7) ||
          (us == BLACK && rank_of(from) == RANK_2)) {
        list.push(Move::make<PROMOTION>(from, onepush, QUEEN));
        list.push(Move::make<PROMOTION>(from, onepush, ROOK));
        list.push(Move::make<PROMOTION>(from, onepush, KNIGHT));
        list.push(Move::make<PROMOTION>(from, onepush, BISHOP));
      } else {
        list.push(Move(from, onepush));
      }
    }

    if ((us == WHITE && rank_of(from) == RANK_2) || (us == BLACK && rank_of(from) == RANK_7)) {
      Square twopush = Square(onepush + (us == WHITE ? NORTH : SOUTH));
      if (position.is_empty(onepush) && position.is_empty(twopush)) {
        Move move(from, twopush);

        list.push(move);
      }
    }
  }

  // gen castling
  auto kingsidecastling = (us == WHITE) ? WHITE_OO : BLACK_OO;
  auto queensidecastling = (us == WHITE) ? WHITE_OOO : BLACK_OOO;

  if (position.can_castle(kingsidecastling) &&
      position.castling_allowed(kingsidecastling)) {
    // king side
    Square to = (us == WHITE) ? g1 : g8;
    list.push(Move::make<CASTLING>(position.king_square(us), to));
  }
  if (position.can_castle(queensidecastling) &&
      position.castling_allowed(queensidecastling)) {
    // queen side caslting
    Square to = (us == WHITE) ? c1 : c8;
    list.push(Move::make<CASTLING>(position.king_square(us), to));
  }
}

void generate_quiscience_moves(Position& position, MoveList& list) {
  Color us = position.side_to_move();
  Color them = ~us;
  Bitboard occupancy = position.all_pieces();

  Bitboard pieces = position.pieces(us, KNIGHT, BISHOP, ROOK, QUEEN, KING);
  while (pieces) {
    Square from = pop_lsb(pieces);
    Piece p = position.piece_on(from);
    Bitboard attacksbb = attacks_bb(type_of(p), from, occupancy);
    attacksbb &= ~position.pieces(us);
    attacksbb &= position.pieces(them);

    while (attacksbb) {
      Square to = pop_lsb(attacksbb);
      Move move(from, to);
      list.push(move);
    }
  }


  Bitboard pawns = position.pieces(us, PAWN);

  while (pawns) {
    Square from = pop_lsb(pawns);

    Bitboard pawnatks = PawnAttacks[us][from];
    Bitboard ep = 0;
    if (position.enpassant_square() != NoSq)
      ep = square_bb(position.enpassant_square());
    pawnatks &= (position.pieces(them) | ep);

    while (pawnatks) {
      Square to = pop_lsb(pawnatks);

      if (to == position.enpassant_square()) {
        list.push(Move::make<ENPASSANT>(from, to));
      } else if ((us == WHITE && rank_of(to) == RANK_8) ||
                 (us == BLACK && rank_of(to) == RANK_1)) {
        list.push(Move::make<PROMOTION>(from, to, QUEEN));
        list.push(Move::make<PROMOTION>(from, to, ROOK));
        list.push(Move::make<PROMOTION>(from, to, KNIGHT));
        list.push(Move::make<PROMOTION>(from, to, BISHOP));
      } else {
        list.push(Move(from, to));
      }
    }

    Square onepush = Square(from + ((us == WHITE) ? NORTH : SOUTH));
    if (position.is_empty(onepush)) {
      if ((us == WHITE && rank_of(from) == RANK_7) ||
          (us == BLACK && rank_of(from) == RANK_2)) {
        list.push(Move::make<PROMOTION>(from, onepush, QUEEN));
        list.push(Move::make<PROMOTION>(from, onepush, ROOK));
        list.push(Move::make<PROMOTION>(from, onepush, KNIGHT));
        list.push(Move::make<PROMOTION>(from, onepush, BISHOP));
      }
    }

  }

}

void legal_filter(Position &position, MoveList &psudo, MoveList &legal) {
  Color us = position.side_to_move();
  Color them = ~us;
  for (auto move : psudo) {
    position.do_move(move);
    if (!position.squares_attacked(position.pieces(us, KING), them)) {
      legal.push(move);
    }
    position.undo_move(move);
  }
}

} // namespace Leaf
