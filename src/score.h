#pragma once

namespace Leaf {
  struct Score {
    int mg = 0;
    int eg = 0;

    constexpr Score() = default;
    constexpr Score(int mg_, int eg_) : mg(mg_), eg(eg_) {}

    Score& operator+=(const Score& other) {
      mg += other.mg;
      eg += other.eg;
      return *this;
    }
    Score& operator-=(const Score& other) {
      mg -= other.mg;
      eg -= other.eg;
      return *this;
    }
    Score operator*(int k) const {
      return {mg * k, eg * k};
    }
  };
  
}
