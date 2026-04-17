#include "perft.h"
#include "movegen.h"
#include "position.h"
#include "random.h"
#include <chrono>

int Leaf::perft(Position &p, int depth) {
  if (depth == 0)
    return 1;

  MoveList fullList, legalList;
  generate_psudo_moves(p, fullList);
  legal_filter(p, fullList, legalList);

  if (depth == 1)
    return legalList.size();

  int nodes = 0;
  for (auto move : legalList) {
    p.do_move(move);
    nodes += perft(p, depth - 1);
    p.undo_move(move);
  }

  return nodes;
}

void Leaf::perft_divide(Position &p, int depth) {
  MoveList fullList, legalList;
  generate_psudo_moves(p, fullList);
  legal_filter(p, fullList, legalList);

  int x = 0;
  for (auto move : legalList) {
    p.do_move(move);
    int nodes = perft(p, depth - 1);
    std::cout << square_to_string(move.from_sq())
              << square_to_string(move.to_sq()) << " : " << nodes << std::endl;
    p.undo_move(move);
    x += nodes;
  }
  std::cout << "nodes searched: " << x << std::endl;
}

void Leaf::perft_run(Position& p, int depth) {
  using namespace std::chrono;

  auto start = high_resolution_clock::now();
  int count = perft(p, depth);
  auto end = high_resolution_clock::now();
  double seconds = duration<double>(end - start).count();

  std::cout << "Nodes " << count << std::endl;
  std::cout << "Time " << seconds << std::endl;
  std::cout << "Nps " << (int)(count/seconds) << std::endl;
}
