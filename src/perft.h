#pragma once

#include "position.h"

namespace Leaf {

int perft(Position &p, int depth);
void perft_divide(Position &p, int depth);
void perft_run(Position& p, int depth);

} // namespace Leaf
