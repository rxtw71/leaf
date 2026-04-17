#include "hash.h"
#include "random.h"
#include "types.h"
#include <cstdlib>

namespace Leaf {
  Hash pieceHashTable[12][64];
  Hash colorHashTable;
  Hash castleHashTable[16];
  Hash epHashTable[8];

  void init_hash() {
    PRNG rng(30293839);

    for (int i = 0;i < 12; i++) {
      for (Square sq = a1; sq < h8; ++sq) {
        pieceHashTable[i][sq] = rng.rand<Hash>();
      }
    }

    for (int i = 0; i < 16; i++) {
      castleHashTable[i] = rng.rand<Hash>();
    }

    for (int i = 0; i < 8; i++) {
      epHashTable[i] = rng.rand<Hash>();
    }

    colorHashTable = rng.rand<Hash>();
  }

  int Piece_to_int(Piece p) {
    switch (p) {
      case W_PAWN : return 0;
      case B_PAWN : return 1;
      case W_KNIGHT : return 2;
      case B_KNIGHT : return 3;
      case W_BISHOP : return 4;
      case B_BISHOP : return 5;
      case W_ROOK : return 6;
      case B_ROOK : return 7;
      case W_QUEEN : return 8;
      case B_QUEEN : return 9;
      case W_KING : return 10;
      case B_KING : return 11;
      default : exit(-1);
    }
    return -1;
  }
  Hash piecehash (Piece p, Square s) {
    return pieceHashTable [Piece_to_int(p)][s];
  }
  Hash colorhash() {
    return colorHashTable;
  }
  Hash ephash(Square s) {
    return epHashTable[file_of(s)];
  } 
  Hash castlehash(uint8_t cr) {
    return castleHashTable[cr];
  }
}
