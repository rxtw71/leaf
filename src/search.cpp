#include "search.h"
#include "eval.h"
#include "killer.h"
#include "movegen.h"
#include "movelist.h"
#include "position.h"
#include "tt.h"
#include "types.h"
#include <chrono>
#include <iostream>

namespace Leaf {

  //Global objects
  TranspositionTable tt;
  Killerr killerr;

  //forward declearations
  int quiscince(Position& p, int ply, int alpha, int beta, SearchInfo& info) {
    info.nodes++;
    if ((info.nodes & 1023) == 0) {
      if (info.timeup())
        info.stop = true;
    }
    if (info.stop) {
      return 0;
    }

    if (p.is_repetition()) {
      if (eval(p) > 0)
        return -10;
      else
        return VALUE_DRAW;
    }

    int stand_pat = eval(p);

    if (stand_pat >= beta) {
      return beta;
    }
    if (stand_pat > alpha) {
      alpha = stand_pat;
    }


    MoveList legal, psudo;
    generate_quiscience_moves(p, psudo);
    legal_filter(p, psudo, legal);
    Move none = Move::none();
    sort_moves(p, legal, none);


    for (Move move : legal) {
      p.do_move(move);
      int score = -quiscince(p, ply + 1, -beta, -alpha, info);
      p.undo_move(move);

      if (score >= beta) {
        return beta;
      }
      if (score > alpha) {
        alpha = score;
      }
    }
    return alpha;
  }

  int search(Position& p, int ply, int depth, int alpha, int beta, SearchInfo& info) {
    if (depth == 0)
      return quiscince(p, ply, alpha, beta, info);

    info.nodes++;
    if ((info.nodes & 1023) == 0) {
      if (info.timeup())
        info.stop = true;
    }
    if (info.stop) {
      return 0;
    }

    if (p.is_repetition()) {
      if (eval(p) > 0)
        return -10;
      else
        return VALUE_DRAW;
    }

    int alphaOrig = alpha;
    int scorett;
    Move movett;
    if (tt.probe(p.get_key(), depth, alpha, beta, scorett, movett)) {
      return scorett;
    }

    Color us = p.side_to_move();
    if (depth >= 3 && !p.squares_attacked(p.king_bb(us), ~us) && p.has_non_pawn_material(p.side_to_move())) {
      int r = (depth > 6) ? -4 : -2;
      p.do_null_move();
      int score = -search(p, ply + 1, depth - 1 + r, -beta, -beta + 1, info);
      p.undo_null_move();

      if (score >= beta)
        return beta;
    }
    
    MoveList legal, psudo;
    generate_psudo_moves(p, psudo);
    legal_filter(p, psudo, legal);
    Move none = Move::none();
    sort_moves(p, legal, none, movett, killerr.table[ply][0], killerr.table[ply][1]);

    if (legal.size() == 0) {
      Color us = p.side_to_move();
      if (p.squares_attacked(p.pieces(us, KING), ~us)) {
        //Chechmate
        return -VALUE_MATE + ply;
      }
      else {
        //stalemate
        return VALUE_DRAW;
      }
    }


    Move bestMove = Move::none();
    int move_count = 0;
    for (Move move : legal) {
      move_count++;

      bool isQuit = !p.is_capture(move);
      bool nocheck = !p.gives_check(move);
      int score;
      p.do_move(move);

      if (depth > 3 && move_count > 3 && isQuit && nocheck) {
        //lmr search
        int r = (move_count > 6) ? 2 : 1;
        score = -search(p, ply + 1, depth - 1 - r, -alpha - 1, alpha, info);

        if (score > alpha)
          score = -search(p, ply + 1, depth - 1, -beta, -alpha, info);
      } else {
        //normal search
        score = -search(p, ply + 1, depth - 1, -beta, -alpha, info);

      }

      p.undo_move(move);

      if (score >= beta) {
        tt.store(p.get_key(), depth, beta, move, LOWER_BOUND);
        if (!p.is_capture(move))
          killerr.add(ply, move);
        return beta;
      }
      if (score > alpha) {
        alpha = score;
        bestMove = move;
      }
    }

    Bound flag;
    if (alpha <= alphaOrig)
      flag = UPPER_BOUND;
    else if (alpha >= beta)
      flag = LOWER_BOUND;
    else 
      flag = EXACT;

    tt.store(p.get_key(), depth, alpha, bestMove, flag);

    return alpha;
  }

  Move root_search(Position& p, int depth, Move& bestmovepassed, int &passedscore, SearchInfo& info, int alpha, int beta) {
    MoveList psudo, legal;
    generate_psudo_moves(p, psudo);;
    legal_filter(p, psudo, legal);
    sort_moves(p, legal, bestmovepassed);


    int bestscore = -VALUE_INFINITE;
    Move bestmove;


    for (auto move : legal) {
      if(info.stop)
        break;


      p.do_move(move);
      int score = -search(p, 1, depth - 1, -beta, -alpha, info);
      p.undo_move(move);

      if (score > bestscore) {
        bestscore = score;
        bestmove = move;
        passedscore = score;
      }
      if (score > alpha) {
        alpha = score;
      }

      if (score >= beta) {
        break;
      }
    }

    tt.store(p.get_key(), depth, bestscore, bestmove, EXACT);

    return bestmove;
  }

  Move iterative_search(Position& p, int maxDepth, int time_limit) {
    Move bestmove = Move::none();
    int score = 0;
    SearchInfo info;
    info.start_time = std::chrono::steady_clock::now();
    info.time_limit = time_limit;

    tt.clear();
    killerr.clear();

    int window = 50;
    int alpha, beta;
    int newscore;



    for (int i = 1;i <= maxDepth; i++) {

      if (i <= 3) {
        alpha = -VALUE_INFINITE;
        beta = VALUE_INFINITE;

        bestmove = root_search(p, i, bestmove, newscore, info, alpha, beta);
      } else {
        alpha = score - window;
        beta = score + window;

        while (true) {
          bestmove = root_search(p, i, bestmove, newscore, info, alpha, beta);
          if (info.stop)
            break;

          if (newscore <= alpha) {
            //low fail;
            alpha = newscore - window;
          }
          else if (newscore >= beta) {
            //high fail;
            beta = newscore + window;
          }
          else
            break;

          window += 75;
        }
      }

      score = newscore;


      if (info.stop)
        break;
      auto now = std::chrono::steady_clock::now();
      auto time = std::chrono::duration_cast<std::chrono::milliseconds>(now - info.start_time).count();
      std::string pv = tt.print_pv(p, maxDepth);

      if (is_mate_score(score)) {
        std::cout << "info depth " << i
                  << " score mate " << mate_in(score)
                  << " nodes " << info.nodes
                  << " time " << time
                  << " pv " << pv
                  << std::endl;
        break;
      } else {
        std::cout << "info depth " << i
                  << " score cp " << score
                  << " nodes " << info.nodes
                  << " time " << time
                  << " pv " << pv <<
                  std::endl;

      }

    }
    return bestmove;
  }

}
