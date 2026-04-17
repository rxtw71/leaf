#include "movegen.h"
#include "movelist.h"
#include "new_search.h"
#include "perft.h"
#include "position.h"
#include "random.h"
#include <cstdlib>
#include <ostream>
#include <sstream>
#include <string>
#include <iostream>
#include <thread>
#include <vector>

namespace Leaf {

  Position p;
  Search search;
  const std::string startpos =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1";

  //proto...
  void command(std::string &line);

  void UCI_NEW_LOOP() {
    std::cout << "Leaf engine 0.1ver" << std::endl;
    p.set_fen(startpos);
    std::string line;
    while (std::getline(std::cin, line)) {
      command(line);
      std::cout.flush();
    }
  }

  void command(std::string &line) {

    std::vector<std::string> cmd;
    std::istringstream iss(line);
    std::string words;

    while (iss >> words) {
      cmd.push_back(words);
    }

    if (cmd.empty())
      return;

    if (cmd[0] == "quit" || cmd[0] == "q") {
      search.stop_now();
      exit(0);
    }
    if (cmd[0] == "uci") {
      std::cout << "id name Leaf" << std::endl;
      std::cout << "id author rxtw71" << std::endl;
      search.list_options();
      std::cout << "uciok" << std::endl;
    }
    if (cmd[0] == "isready")
      std::cout << "readyok" << std::endl;

    if (cmd[0] == "d")
      p.print();

    if (cmd[0] == "stop") {
      search.stop_now();
    }

    if (cmd[0] == "go") {

      if (cmd[1] == "depth") {
        int maxdepth = std::stoi(cmd[2]);

        std::thread t([&, maxdepth] {
          //Move best = iterative_search(p, maxdepth);
          Move best = search.iterative_search(p, maxdepth);
          std::cout << "bestmove " << move_to_string(best) << std::endl;
        });
        t.detach();
        //Move best = search.iterative_search(p, maxdepth);
        //std::cout << "bestmove " << move_to_string(best) << std::endl;
        return;
      } 

      if (cmd[1] == "perft") {
        int d = std::stoi(cmd[2]);
        perft_run(p, d);
      }
      if (cmd[1] == "perftd") {
        int d = std::stoi(cmd[2]);
        perft_divide(p, d);
      }

    }

    if (cmd[0] == "setoption") {
      search.set_options(cmd[2], cmd[4]);
      return;
    }

    if (cmd[0] == "position") {

      if (cmd[1] == "startpos") {
        p.set_fen("rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0 1");
      } else {

        std::string pos = cmd[2] + " " + cmd[3] + " " + cmd[4] + " " + cmd[5]  + " " + cmd[6] + " " + cmd[7];
        p.set_fen(pos);
      }


      bool moves = false;
      for (auto word : cmd) {
        if (word == "moves") {
          moves = true;
          continue;
        }

        if (!moves)
          continue;

        
        std::string fromstr = std::string() + word[0] + word[1];
        std::string tostr = std::string() + word[2] + word[3];
        Square from = string_to_square(fromstr);
        auto to = string_to_square(tostr);

        MoveList list;
        generate_psudo_moves(p, list);
        Move move = Move::none(); 

        for (auto m : list) {
          if (m.from_sq() == from && m.to_sq() == to) {
            move = m;
            if (move.type_of() == PROMOTION) {
              PieceType pt = (word[4] == 'q')      ? QUEEN
                         : (word[4] == 'r')    ? ROOK
                         : (word[4] == 'b') ? BISHOP
                                              : KNIGHT;
              move = Move::make<PROMOTION>(from, to, pt);
            }
            break;
          }
        }

        Move none = Move::none();
        if (move == none)
          exit(-1);
        p.do_move(move);

      }
      return;
    }
    return;
  }
}
