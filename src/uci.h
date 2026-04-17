#pragma once

#include <string>
#include <vector>

namespace Leaf {

void UCI_LOOP();
void handle_commands(std::string &line);
void handle_perft(std::vector<std::string> &cmd);
void handle_perft_divide(std::vector<std::string> &cmd);
void handle_moves(std::vector<std::string> &cmd);

} // namespace Leaf
