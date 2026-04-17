#pragma once

#include "position.h"
#include <chrono>
#include <cstdint>

namespace Leaf {

  struct SearchInfo {
    uint64_t nodes = 0;
    bool stop = false;
    int time_limit = -1;
    std::chrono::steady_clock::time_point start_time;

    inline bool timeup() {
      auto now = std::chrono::steady_clock::now();
      auto eplased = std::chrono::duration_cast<std::chrono::milliseconds>(now - start_time).count();
      return eplased >= time_limit;
    }
  };

  Move root_search(Position& p, int depth, Move& bestmovepassed);
  Move iterative_search(Position& p, int maxDepth, int time_limit = 9999999);
}
