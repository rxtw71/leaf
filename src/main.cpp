#include "bitboard.h"
#include "hash.h"
#include "pst.h"
#include "nuci.h"

int main() {
  // init essential bitboards
  Leaf::init();
  Leaf::init_hash();
  Leaf::init_pst();
  Leaf::UCI_NEW_LOOP();
}
