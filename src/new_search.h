#pragma once

#include "position.h"
#include <string>

namespace Leaf {


  class Search {
    public:
    //Search functions
    Move iterative_search(Position& p, int MaxDepth);

    public:
    bool stopped();
    void stop_now();
    bool timeUp();
    void set_options(std::string option, std::string value);
    void list_options();
  };

}
