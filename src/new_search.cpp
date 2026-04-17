#include "eval.h"
#include "hash.h"
#include "movegen.h"
#include "movelist.h"
#include "position.h"
#include "tt.h"
#include "types.h"
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <ostream>
#include <string>

namespace Leaf {
  TranspositionTable TT;
  Killer killer;

  struct Searchinfo {
    uint64_t nodes;
    int score;

    std::atomic<bool> stop;
    std::chrono::steady_clock::time_point start_time;
    int timeLimit; //milliseconds
                            //
    inline void reset(int limit = 99999) {
      nodes = 0;
      score = 0;
      stop.store(false);
      start_time = std::chrono::steady_clock::now();
      timeLimit = limit;
    }

    void print(Position& p, int depth, int maxdepth) {
      auto now = std::chrono::steady_clock::now();
      int current = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time).count();
      std::string scoreinfo;

      if (is_mate_score(score))
        scoreinfo = "mate " + std::to_string(mate_in(score));
      else
        scoreinfo = "cp " + std::to_string(score);

      std::string pv = TT.print_pv(p, maxdepth);

      std::cout << "info "
                << "depth " << depth
                << " score " << scoreinfo
                << " nodes " << nodes
                << " time " << current
                << " pv " << pv
                << std::endl;
    }

  };

  struct SearchConfig {
    bool useTT = true;
    bool useKILLER = true;
    bool useNULL = true;
    bool useASP = true;
    bool useLMR = true;
  };
  SearchConfig config;




  class Search {
    //essentials
    Searchinfo info;


    public:
    //Search functions
    int quiescence_search(Position& p, int ply, int alpha, int beta);
    int search(Position& p, int depth, int ply, int alpha, int beta);
    Move root_search(Position& p, int depth, int alpha, int beta, Move prvIteration);
    Move iterative_search(Position& p, int MaxDepth);

    public:
    bool stopped();
    void stop_now();
    bool timeUp();
    void set_options(std::string option, std::string value);
    void list_options();
  };

  bool Search::stopped() {
    return info.stop.load();
  }
  void Search::stop_now() {
    info.stop.store(true);
  }
  bool Search::timeUp() {
    auto now = std::chrono::steady_clock::now();
    auto elpased = std::chrono::duration_cast<std::chrono::milliseconds>(now - info.start_time).count();
    return elpased >= info.timeLimit;
  }



  //ID search
  Move Search::iterative_search(Position& p, int MaxDepth) {
    Move bestmove = Move::none();
    TT.clear();
    info.reset();
    info.stop.store(false);


    int alpha = -VALUE_INFINITE;
    int beta = VALUE_INFINITE;

    for (int i = 1; i <= MaxDepth; i++) {
      int window = 50;

      if (config.useASP) {
        //aspiration window search
        if (i < 3) {
          bestmove = root_search(p, i, alpha, beta, bestmove);
        } else {
          alpha = info.score - window;
          beta = info.score + window;

          while (true) {

            if (window > 1000) {
              alpha = -VALUE_INFINITE;
              beta = VALUE_INFINITE;
            }

            bestmove = root_search(p, i, alpha, beta, bestmove);

            if (stopped())
              break;

            if (info.score <= alpha) {
              alpha = info.score - window;
            } else if (info.score >= beta) {
              beta = info.score + window;
            } else {
              break;
            }

            window += 75;
            
          }
        }

      } else {
        //aspiration window turn off
        bestmove = root_search(p, i, alpha, beta, bestmove);
      }

      if (stopped())
        break;

      info.print(p, i, MaxDepth);

    }

    return bestmove;
  }

  Move Search::root_search(Position& p, int depth, int alpha, int beta, Move prvIteration) {
    Move bestmove = Move::none();
    int bestscore = -VALUE_INFINITE;


    MoveList legal, psudo;
    generate_psudo_moves(p, psudo);
    legal_filter(p, psudo, legal);
    sort_moves(p, legal, prvIteration);

    for (auto move : legal) {
      p.do_move(move);
      int score = -search(p, depth - 1, 1, -beta, -alpha);
      p.undo_move(move);

      if (score > bestscore) {
        bestscore = score;
        bestmove = move;
        info.score = score;
      }
      if (score > alpha) {
        alpha = score;
      }
      if (score >= beta) {
        break;
      }
    }

    TT.store(p.get_key(), depth, bestscore, bestmove, EXACT);
    return bestmove;
  }

  int Search::search(Position& p, int depth, int ply, int alpha, int beta) {

    if ((info.nodes & 1023) == 0) {
      if (timeUp()) {
        stop_now();
        return 0;
      }
    }


    if (stopped())
      return 0;

    if (depth <= 0) {
      return quiescence_search(p, ply, alpha, beta);
    }

    if (p.is_repetition()) {
      if (eval(p) > 0)
        return -10;
      else
        return VALUE_DRAW;
    }

    info.nodes++;

    int alphaOrig = alpha;
    Move moveTT = Move::none();
    int scoreTT;

    if (config.useTT) {
      if (TT.probe(p.get_key(), depth, alpha, beta, scoreTT, moveTT)) {
        return scoreTT;
      }
    }



    MoveList legal, psudo;
    generate_psudo_moves(p, psudo);
    legal_filter(p, psudo, legal);
    sort_moves(p, legal, moveTT, killer.probe(ply, 0), killer.probe(ply, 1));

    if (legal.size() == 0) {
      Color us = p.side_to_move();
      if (p.squares_attacked(p.king_square(us), ~us))
        return -VALUE_MATE + ply;
      else
        return VALUE_DRAW;
    }

    Color us = p.side_to_move();
    if (config.useNULL) {

      if (depth > 3 && p.has_non_pawn_material(us) && !p.squares_attacked(p.king_square(us), ~us)) {
        int r = (depth > 6) ? 4 : 2;
        p.do_null_move();
        int score = -search(p, depth - 1 - r, ply + 1, -beta, -beta + 1);
        p.undo_null_move();

        if (score >= beta)
          return beta;
      }

    }



    int bestscore = -VALUE_INFINITE;
    Move bestmove = Move::none();
    int score;

    int movecount = 0;
    for (auto move : legal) {
      movecount++;

      if (stopped())
        return 0;

      Hash before = p.get_key();
      bool isQuit = !p.is_capture(move);
      bool nocheck = !p.gives_check(move);
      p.do_move(move);

      if (config.useLMR) {
        
        // LRM
        if (depth > 3 && isQuit && nocheck && movecount > 3) {
          int r = (movecount > 6) ? 2 : 1;
          score = -search(p, depth - 1 - r, ply + 1, -alpha - 1, -alpha);

          if (score > alpha)
            score = -search(p, depth - 1, ply + 1, -beta, -alpha);
        } else {
          score = -search(p, depth - 1, ply + 1, -beta, -alpha);
        }

      } else {
        score = -search(p, depth - 1, ply + 1, -beta, -alpha);
      }


      p.undo_move(move);

      if (score > bestscore) {
        bestscore = score;
        bestmove = move;


      }
      if (score > alpha) {
        alpha = score;
      }
      if (score >= beta) {
        if (config.useTT) {
          TT.store(p.get_key(), depth, beta, move, LOWER_BOUND);
        }
        if (config.useKILLER && !p.is_capture(move))
          killer.add(ply, move);
        return beta;
      }

    }

    if (config.useTT) {
      Bound flag;
      if (bestscore <= alphaOrig)
        flag = UPPER_BOUND;
      else if (bestscore >= beta)
        flag = LOWER_BOUND;
      else
        flag = EXACT;

      TT.store(p.get_key(), depth, bestscore, bestmove, flag);
    }

    return bestscore;
  }

  int Search::quiescence_search(Position& p, int ply, int alpha, int beta) {
    info.nodes++;


    if ((info.nodes & 1023) == 0) {
      if (timeUp()) {
        stop_now();
        return 0;
      }
    }

    if (stopped())
      return 0;


    int stand_pat = eval(p);

    if (p.is_repetition()) {
      if (stand_pat > 0)
        return -10;
      else
        return VALUE_DRAW;
    }

    if (p.is_repetition()) {
      if (stand_pat > 0)
        return -10;
      else
        return VALUE_DRAW;
    }

    if (stand_pat >= beta)
      return beta;
    if (stand_pat > alpha)
      alpha = stand_pat;

    Move null = Move::null();

    MoveList psudo, legal;
    generate_quiscience_moves(p, psudo);
    legal_filter(p, psudo, legal);
    //sort_moves(p, legal, null);

    int bestscore = -VALUE_INFINITE;

    for (auto move : legal) {

      if (stopped())
        return 0;

      p.do_move(move);
      int score = -quiescence_search(p, ply + 1, -beta, -alpha);
      p.undo_move(move);

      if (score > bestscore) {
        bestscore = score;
      }

      if (score >= beta)
        return beta;

      if (score > alpha)
        alpha = score;
    }
    return alpha;
  }

  void Search::set_options(std::string option, std::string value) {
    if (option == "useTT")
      config.useTT = (value == "true");
    else if (option == "useNULL")
      config.useNULL = (value == "true");
    else if (option == "useASP")
      config.useASP = (value == "true");
  }

  void Search::list_options() {
    std::cout << "option name useTT type check default true" << std::endl; 
    std::cout << "option name useASP type check default true" << std::endl; 
    std::cout << "option name useNULL type check default true" << std::endl; 
    std::cout << "option name useLMR type check default true" << std::endl; 
  }

}
