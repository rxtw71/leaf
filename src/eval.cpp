#include "eval.h"
#include "bitboard.h"
#include "position.h"
#include "pst.h"
#include "score.h"
#include "types.h"

namespace Leaf {

  
  inline int blend (const Score& s, int phase) {
    return (s.mg * phase + s.eg * (24 - phase)) / 24;
  }

  //Mat eval
  Score material(Position& p) {
    static constexpr Score PAWN_VALUE(100, 120);
    static constexpr Score KNIGHT_VALUE = {320, 300};
    static constexpr Score BISHOP_VALUE = {320, 350};
    static constexpr Score ROOK_VALUE = {500, 510};
    static constexpr Score QUEEN_VALUE = {900, 900};
    static constexpr Score BISHOP_BONUS = {20, 40};

    Score s;

    int wp = popcount(p.pieces(WHITE, PAWN));
    int bp = popcount(p.pieces(BLACK, PAWN));
    int wn = popcount(p.pieces(WHITE, KNIGHT));
    int bn = popcount(p.pieces(BLACK, KNIGHT));
    int wb = popcount(p.pieces(WHITE, BISHOP));
    int bb = popcount(p.pieces(BLACK, BISHOP));
    int wr = popcount(p.pieces(WHITE, ROOK));
    int br = popcount(p.pieces(BLACK, ROOK));
    int wq = popcount(p.pieces(WHITE, QUEEN));
    int bq = popcount(p.pieces(BLACK, QUEEN));

    s += PAWN_VALUE * (wp - bp);
    s += KNIGHT_VALUE * (wn - bn);
    s += BISHOP_VALUE * (wb - bb);
    s += ROOK_VALUE * (wr - br);
    s += QUEEN_VALUE * (wq - bq);

    if (wb > 1)
      s += BISHOP_BONUS;
    if (bb > 2)
      s -= BISHOP_BONUS;

    return s;
  }

  Score pst_eval(Position& p) {
    Score s;

    for (PieceType pt = PAWN; pt <= KING; ++pt) {
      Bitboard wp = p.pieces(WHITE, pt);
      Bitboard bp = p.pieces(BLACK, pt);

      while (wp) {
        Square sq = pop_lsb(wp);
        s += pst[pt][sq];
      }
      while (bp) {
        Square sq = pop_lsb(bp);
        s -= pst[pt][flip_rank(sq)];
      }
    }

    return s;
  }

  Score pawn_structure(Position& p, Color us) {
    static constexpr Score DOUBLED(15, 30);
    static constexpr Score ISOLATED(13, 20);
    Score s;

    Bitboard pawns = p.pieces(us, PAWN);
    for (File file = FILE_A; file <= FILE_H; ++file) {
      int count = popcount(pawns & file_bb(file));
      if (count > 1)
        s -= DOUBLED * (count - 1);

      if (!(pawns & adjacent_file_bb(file))) {
        s -= ISOLATED * count;
      }

    }

    return s;
  }

  Score pawn_sheild(Position& p, Color us) {
    Square king = p.king_square(us);
    File f = file_of(king);
    Rank r = rank_of(king);
    int sheild = 0;

    for (int df = -1; df <= 1; df++) {
      File nf = File(f + df);
      if (nf > FILE_H || nf < FILE_A)
        continue;

      Square sq;
      (us == WHITE) ? sq = make_square(nf, Rank(r + 1)) : sq = make_square(nf, Rank(r - 1));
      if (!is_ok(sq))
        continue;

      Piece pc = make_piece(us, PAWN);
      if (p.piece_on(sq) == pc)
        sheild++;

      if (df == 0) {
        Square s2;
        (us == WHITE) ? s2 = make_square(nf, Rank(r + 2)) : s2 = make_square(nf, Rank(r - 2));

        if (p.piece_on(s2) == pc)
          sheild++;
      }
    }
    Score s;
    s.mg -= (3 - sheild) * 40;
    return s;
  }



  int game_phase(Position& p) {
    int phase = 0;
    phase += popcount(p.pieces(KNIGHT)) * 1;
    phase += popcount(p.pieces(BISHOP)) * 1;
    phase += popcount(p.pieces(ROOK)) * 2;
    phase += popcount(p.pieces(QUEEN)) * 4;
    return (phase < 24) ? phase : 24;
  }

  int eval(Position &p) {

    Score s = material(p);
    s += pst_eval(p);
    s += pawn_sheild(p, WHITE);
    s -= pawn_sheild(p, BLACK);
    s += pawn_structure(p, WHITE);
    s -= pawn_structure(p, BLACK);

    int phase = game_phase(p);
    int score = blend(s, phase);
    return (p.side_to_move() == WHITE) ? score : -score;
  }

}
