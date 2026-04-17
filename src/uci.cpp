#include "uci.h"
#include "bitboard.h"
#include "movegen.h"
#include "movelist.h"
#include "perft.h"
#include "position.h"
#include "random.h"
#include "search.h"
#include "types.h"
#include <cstdlib>
#include <iostream>
#include <memory>
#include <ostream>
#include <sstream>
#include <string>
#include <vector>

namespace Leaf {

Position position;
static const std::string startpos =
    "rnbqkbnr/pppppppp/8/8/8/8/PPPPPPPP/RNBQKBNR w KQkq - 0";
static const std::string UNKNOWN = "command not underatood";

// forward decs
void handle_perft(std::vector<std::string> &cmd);
void handle_perft_divide(std::vector<std::string> &cmd);
void handle_perft_run(std::vector<std::string> &cmd);
void handle_moves(std::vector<std::string> &cmd);
void handle_search(std::vector<std::string> &cmd);

void UCI_LOOP() {
  position.set_fen(startpos);
  std::cout << "Leaf engine 0.1ver" << std::endl;
  std::string line;
  while (std::getline(std::cin, line)) {
    handle_commands(line);
  }
}

void handle_commands(std::string &line) {

  // basic commands
  if (line == "uci") {
    std::cout << "id name Leaf" << std::endl;
    std::cout << "id author rxtw71" << std::endl;
    std::cout << "uciok" << std::endl;
    return;
  } else if (line == "isready") {
    std::cout << "readyok" << std::endl;
    return;
  } else if (line == "quit" || line == "q") {
    exit(0);
  } else if (line == "d" || line == "print") {
    position.print();
    return;
  }

  if (line == " " || line == "")
    return;

  std::vector<std::string> cmd;
  std::istringstream iss(line);
  std::string word;

  while (iss >> word) {
    cmd.push_back(word);
  }

  // not basic commands
  if (cmd[0] == "go") {
    if (cmd[1] == "perft") {
      handle_perft(cmd);
      return;
    } else if (cmd[1] == "perftd") {
      handle_perft_divide(cmd);
      return;
    } else if (cmd[1] == "perftr") {
      handle_perft_run(cmd);
      return;
    }

    else if (cmd[1] == "depth") {
      handle_search(cmd);
      return;
    }
  }
  if (cmd[0] == "position") {
    handle_moves(cmd);
    return;
  }
}

void handle_moves(std::vector<std::string> &cmd) {
  std::string pos = "";
  if (cmd[1] == "startpos") {
    pos = startpos;
  } else if (cmd[1] == "fen") {
    pos = cmd[2] + " " + cmd[3] + " " + cmd[4] + " " + cmd[5] + " " + cmd[6] +
          " " + cmd[7];
  } else {
    pos = cmd[1] + " " + cmd[2] + " " + cmd[3] + " " + cmd[4] + " " + cmd[5] +
          " " + cmd[6];
  }
  std::cout << pos << std::endl;
  position.set_fen(pos);
  bool has_moves = false;
  for (auto str : cmd) {
    if (str == "moves" || str == "move") {
      has_moves = true;
      continue;
    }

    if (!has_moves)
      continue;


    std::string fromstr = std::string() + str[0] + str[1];
    std::string tostr = std::string() + str[2] + str[3];
    Square from = string_to_square(fromstr);
    auto to = string_to_square(tostr);

    MoveList list;
    generate_psudo_moves(position, list);
    Move move;

    for (auto m : list) {
      if (m.from_sq() == from && m.to_sq() == to) {
        move = m;
        if (move.type_of() == PROMOTION) {
          PieceType pt = (str[4] == 'q')      ? QUEEN
                         : (str[4] == 'r')    ? ROOK
                         : (str[4] == BISHOP) ? BISHOP
                                              : KNIGHT;
          move = Move::make<PROMOTION>(from, to, pt);
        }
        break;
      }
    }
    if (!move.is_ok()) {
      exit(-1);
    }
    position.do_move(move);
  }
  return;
}

void handle_perft(std::vector<std::string> &cmd) {
  int depth = std::stoi(cmd[2]);
  std::cout << "Perft depth " << depth << " nodes:" << perft(position, depth)
            << std::endl;
}
void handle_perft_divide(std::vector<std::string> &cmd) {
  int depth = std::stoi(cmd[2]);
  perft_divide(position, depth);
}
void handle_perft_run(std::vector<std::string> &cmd) {
  int depth = std::stoi(cmd[2]);
  perft_run(position, depth);
}


void handle_search(std::vector<std::string> &cmd) {
  int depth = std::stoi(cmd[2]);
  Move bestmove = iterative_search(position, depth);
  std::string from = square_to_string(bestmove.from_sq());
  std::string to = square_to_string(bestmove.to_sq());

  if (bestmove.type_of() == PROMOTION) {
    std::string p;
    switch (bestmove.promotion_type()) {
      case QUEEN: p = "q"; break;
      case ROOK: p = "r"; break;
      case BISHOP: p = "b"; break;
      case KNIGHT: p = "n"; break;
      default: p = "?";
    }
    std::cout << "bestmove " << from << to << p << std::endl;
  } else {
    std::cout << "bestmove " << from << to << std::endl;
  }
}

} // namespace Leaf
