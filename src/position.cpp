#include "position.h"
#include "bitboard.h"
#include "hash.h"
#include "random.h"
#include "types.h"
#include <cctype>
#include <cstdlib>
#include <iostream>
#include <sstream>
#include <string>

namespace Leaf {

void Position::do_move(Move &move) {
  auto state = states.back();
  Square from = move.from_sq();
  Square to = move.to_sq();
  Color us = side_to_move();
  Piece p = piece_on(from);

  key ^= castlehash(castling_rights());
  if (enpassant_square() != NoSq)
    key ^= ephash(enpassant_square());

  state.enpassant = NoSq;
  state.captured = NO_PIECE;

  if (move.type_of() == CASTLING) {
    // castling
    CastlingRights cr;
    if (to == g1)
      cr = WHITE_OO;
    else if (to == g8)
      cr = BLACK_OO;
    else if (to == c1)
      cr = WHITE_OOO;
    else if (to == c8)
      cr = BLACK_OOO;

    Square rfrom = castlingrooksquare[cr];
    Square rto = (to == g1 || to == g8) ? Square(f1 + (to == g8) * 56)
                                        : Square(d1 + (to == c8) * 56);

    move_piece(from, to);
    move_piece(rfrom, rto);

  } else if (move.type_of() == ENPASSANT) {
    // enpassant
    move_piece(from, to);
    Bitboard capturebb = (us == WHITE) ? shift<SOUTH>(square_bb(to))
                                       : shift<NORTH>(square_bb(to));
    Square capture = lsb(capturebb);
    remove_piece(capture);

  } else if (move.type_of() == PROMOTION) {
    // promotion
    state.captured = piece_on(to);
    remove_piece(from);
    remove_piece(to);
    place_piece(make_piece(us, move.promotion_type()), to);

  } else {
    // Normal moves
    state.captured = piece_on(to);
    remove_piece(to);
    move_piece(from, to);

    if (type_of(p) == PAWN) {
      if (std::abs(rank_of(from) - rank_of(to)) == 2) {

        Bitboard doublepush = (us == WHITE) ? shift<SOUTH>(square_bb(to))
                                            : shift<NORTH>(square_bb(to));
        state.enpassant = lsb(doublepush);

      }
    }
  }

  // remove cr CastlingRights
  state.castlingRights &= castlingrightmask[from];
  state.castlingRights &= castlingrightmask[to];

  states.push_back(state);
  key ^= castlehash(castling_rights());
  key ^= colorhash();
  turn = ~ us;
  if (enpassant_square() != NoSq)
    key ^= ephash(enpassant_square());

  states.back().key = key;

}

void Position::do_null_move(Move move) {
  if (enpassant_square() != NoSq)
    key ^= ephash(enpassant_square());
  key ^= colorhash();
  auto state = states.back();
  state.enpassant = NoSq;
  state.key = key;
  states.push_back(state);
  turn = ~turn;
}

void Position::undo_null_move(Move move) {
  states.pop_back();
  key = states.back().key;
  turn = ~turn;
}

void Position::undo_move(Move& move) {
  //clear key
  key ^= castlehash(castling_rights());
  if (enpassant_square() != NoSq)
    key ^= ephash(enpassant_square());

  StateInfo state = states.back();
  states.pop_back();
  turn = ~turn;
  Color us = side_to_move();
  Color them = ~us;
  Square from = move.from_sq();
  Square to = move.to_sq();

  if (enpassant_square() != NoSq)
    key ^= ephash(enpassant_square());
  key ^= castlehash(castling_rights());
  key ^= colorhash();

  if (move.type_of() == PROMOTION) {
    remove_piece(to);
    place_piece(make_piece(us, PAWN), from);
    if (state.captured != NO_PIECE)
      place_piece(state.captured, to);
  } else if (move.type_of() == ENPASSANT) {
    Bitboard cappawn = (us == WHITE) ? shift<SOUTH>(square_bb(to))
                                     : shift<NORTH>(square_bb(to));
    Square capPawn = lsb(cappawn);
    place_piece(make_piece(them, PAWN), capPawn);
    move_piece(to, from);
  } else if (move.type_of() == CASTLING) {
    CastlingRights cr;
    if (to == g1)
      cr = WHITE_OO;
    else if (to == g8)
      cr = BLACK_OO;
    else if (to == c1)
      cr = WHITE_OOO;
    else if (to == c8)
      cr = BLACK_OOO;

    Square rfrom = castlingrooksquare[cr];
    Square rto = (to == g1 || to == g8) ? Square(f1 + (to == g8) * 56)
                                        : Square(d1 + (to == c8) * 56);

    move_piece(to, from);
    move_piece(rto, rfrom);

  } else {
    move_piece(to, from);
    if (state.captured != NO_PIECE)
      place_piece(state.captured, to);
  }

}

void Position::clear() {
  for (Square s = a1; s <= h8; ++s) {
    board[s] = NO_PIECE;
  }
  for (auto &bb : piecesByColor)
    bb = 0;
  for (auto &bb : pieceByType)
    bb = 0;
  allPieces = 0;
  states.clear();

  StateInfo state;
  state.captured = NO_PIECE;
  state.castlingRights = NO_CASTLING;
  state.enpassant = NoSq;
  state.rule50 = 0;
  key = 0;

  states.push_back(state);
}

void Position::init_castling() {

  for (auto &x : castlingrightmask)
    x = ANY_CASTLING;
  for (auto &x : castlingrooksquare)
    x = NoSq;

  Square white_king = king_square(WHITE);
  Square black_king = king_square(BLACK);
  Bitboard white_rooks = pieces(WHITE, ROOK);
  Bitboard black_rooks = pieces(BLACK, ROOK);
  Square whitekingrook = NoSq, blackkingrook = NoSq, whitequeenrook = NoSq,
         blackqueenrook = NoSq;

  while (white_rooks) {
    Square s = pop_lsb(white_rooks);
    if (file_of(s) > file_of(white_king))
      whitekingrook = s;
    else
      whitequeenrook = s;
  }
  while (black_rooks) {
    Square s = pop_lsb(black_rooks);
    if (file_of(s) > file_of(black_king))
      blackkingrook = s;
    else
      blackqueenrook = s;
  }

  if (can_castle(WHITE_OO)) {
    castlingrooksquare[WHITE_OO] = whitekingrook;
    castlingrightmask[whitekingrook] = ~WHITE_OO;
    betweenkingrook[WHITE_OO] = between_bb(whitekingrook, white_king);
    kingspath[WHITE_OO] = between_bb(white_king, g1) | white_king;
  }
  if (can_castle(BLACK_OO)) {
    castlingrooksquare[BLACK_OO] = blackkingrook;
    castlingrightmask[blackkingrook] = ~BLACK_OO;
    betweenkingrook[BLACK_OO] = between_bb(blackkingrook, black_king);
    kingspath[BLACK_OO] = between_bb(black_king, g8) | black_king;
  }
  if (can_castle(WHITE_OOO)) {
    castlingrooksquare[WHITE_OOO] = whitequeenrook;
    castlingrightmask[whitequeenrook] = ~WHITE_OOO;
    betweenkingrook[WHITE_OOO] = between_bb(whitequeenrook, white_king);
    kingspath[WHITE_OOO] = between_bb(white_king, c1) | white_king;
  }
  if (can_castle(BLACK_OOO)) {
    castlingrooksquare[BLACK_OOO] = blackqueenrook;
    castlingrightmask[blackqueenrook] = ~BLACK_OOO;
    betweenkingrook[BLACK_OOO] = between_bb(blackqueenrook, black_king);
    kingspath[BLACK_OOO] = between_bb(black_king, c8) | black_king;
  }
  castlingrightmask[white_king] = ~WHITE_CASTLING;
  castlingrightmask[black_king] = ~BLACK_CASTLING;
}

bool Position::set_fen(const std::string fen) {
  // CLEAR POSITION
  clear();
  StateInfo &state = states.back();

  // new fresh
  std::istringstream iss(fen);
  std::string placement, side, castling, ep, halfmove;

  if (!(iss >> placement >> side >> castling >> ep >> halfmove))
    return false;

  Square sq = a8;

  for (char c : placement) {
    if (c == '/') {
      sq -= Direction(16);
    } else if (std::isdigit(c)) {
      sq += Direction(c - '0');
    } else {
      Piece p = NO_PIECE;

      switch (c) {
      case 'P':
        p = W_PAWN;
        break;
      case 'R':
        p = W_ROOK;
        break;
      case 'N':
        p = W_KNIGHT;
        break;
      case 'B':
        p = W_BISHOP;
        break;
      case 'Q':
        p = W_QUEEN;
        break;
      case 'K':
        p = W_KING;
        break;
      case 'p':
        p = B_PAWN;
        break;
      case 'r':
        p = B_ROOK;
        break;
      case 'n':
        p = B_KNIGHT;
        break;
      case 'b':
        p = B_BISHOP;
        break;
      case 'q':
        p = B_QUEEN;
        break;
      case 'k':
        p = B_KING;
        break;
      default:
        return false;
      }

      place_piece(p, sq);
      sq += Direction(1);
    }
  }

  turn = (side == "w") ? WHITE : BLACK;

  if (castling.find('K') != std::string::npos)
    state.castlingRights |= WHITE_OO;
  if (castling.find('Q') != std::string::npos)
    state.castlingRights |= WHITE_OOO;
  if (castling.find('k') != std::string::npos)
    state.castlingRights |= BLACK_OO;
  if (castling.find('q') != std::string::npos)
    state.castlingRights |= BLACK_OOO;
  if (ep == "-") {
    state.enpassant = NoSq;
  } else {
    state.enpassant = string_to_square(ep);
  }

  init_castling();
  key = compute_full_hash();
  states.back().key = key;

  return true;
}

bool Position::squares_attacked(Bitboard bb, Color by) {
  Bitboard atks = (by == WHITE) ? pawn_attacks_bb<WHITE>(pieces(by, PAWN))
                                : pawn_attacks_bb<BLACK>(pieces(by, PAWN));

  Bitboard attacker = pieces(by, KNIGHT);
  while (attacker) {
    Square s = pop_lsb(attacker);
    atks |= attacks_bb(KNIGHT, s, all_pieces());
  }
  attacker = pieces(by, BISHOP);
  while (attacker) {
    Square s = pop_lsb(attacker);
    atks |= attacks_bb(BISHOP, s, all_pieces());
  }
  attacker = pieces(by, ROOK);
  while (attacker) {
    Square s = pop_lsb(attacker);
    atks |= attacks_bb(ROOK, s, all_pieces());
  }
  attacker = pieces(by, QUEEN);
  while (attacker) {
    Square s = pop_lsb(attacker);
    atks |= attacks_bb(QUEEN, s, all_pieces());
  }
  atks |= attacks_bb(KING, king_square(by), all_pieces());

  return (atks & bb) != 0;
}

void Position::print() {
  std::string pctochar = ".PNBRQKx?pnbrqk ";
  for (Rank r = RANK_8; r >= RANK_1; --r) {
    std::cout << int(r + 1) << " ";
    for (File f = FILE_A; f <= FILE_H; ++f) {
      Piece p = board[make_square(f, r)];
      std::cout << pctochar[p] << " ";
    }
    std::cout << std::endl;
  }
  std::cout << "X A B C D E F G H" << std::endl;
  std::cout << "Key " << key << std::endl;
}

Hash Position::compute_full_hash() {
  Hash key = 0;

  for (Square s = a1; s <= h8; ++s) {
    Piece p = board[s];
    if (p == NO_PIECE)
      continue;
    key ^= piecehash(p, s);
  }

  key ^= castlehash(castling_rights());

  if (enpassant_square() != NoSq && can_capture_ep())
    key ^= ephash(enpassant_square());

  if (side_to_move() == BLACK)
    key ^= colorhash();

  return key;
}

} // namespace Leaf
