#include "pst.h"
#include "bitboard.h"
#include "types.h"
#include "score.h"

namespace Leaf {

  Score pst[PIECE_TYPE_NB][SQUARE_NB];

  static constexpr int PawnFile[] = {
    -3, -1, 0, 1, 1, 0, -1, -3
  };
  static constexpr int Knightline[] = {
    -4, -2, 0, 1, 1, 0, -2, -4
  };
  static constexpr int Knightrank[] = {
    -2, -1, 0, 1, 2, 3, 2, 1
  };
  static constexpr int Bishopline[] = {
    -3, -1, 0, 1, 1, 0, -1, -3
  };
  static constexpr int kingline[] = {
    2, 3, 1, 0, 0, 1, 3, 2
  };

  void init_pst() {
    for (Square s = a1; s <= h8; ++s) {
      File file = file_of(s);
      Rank rank = rank_of(s);

      //Pawnnnn
      Score score;

      score.mg += PawnFile[file] * 5;
      score.eg += PawnFile[file] * 3;

      if ((file == FILE_D || file == FILE_E) && (rank == RANK_4)) {
        score.mg += 60;
        score.eg += 10;
      }

      score.mg += rank * 2;
      score.eg += rank * 8;

      if (rank == RANK_7)
        score.eg += 10;

      pst[PAWN][s] = score;

      //Knightttt
      Score knightscore;

      knightscore.mg += (Knightline[file] + Knightline[rank]) * 8;
      knightscore.eg += (Knightline[file] + Knightline[rank]) * 4;

      knightscore.mg += Knightrank[rank] * 5;
      knightscore.eg += Knightrank[rank] * 3;

      if (rank == RANK_1)
        knightscore.mg -= 7;

      if (s == a8 || s == h8)
        knightscore.mg -= 40;

      pst[KNIGHT][s] = knightscore;

      //BISHOPPPPP
      Score bishopscore;
      bishopscore.mg += (Bishopline[file] + Bishopline[rank]) * 6;
      bishopscore.eg += (Bishopline[file] + Bishopline[rank]) * 4;

      int diag = abs(file - rank);
      bishopscore.mg += (7 - diag) * 2;
      bishopscore.eg += (7 - diag) * 3;

      if (rank >= RANK_2)
        bishopscore.mg += 10;

      if (rank == RANK_1)
        bishopscore.mg -= 15;

      pst[BISHOP][s] = bishopscore;

      //kinggg
      Score kingscore;
      kingscore.mg += (kingline[file] + kingline[rank]) * 10;
      kingscore.mg -= (Knightline[file] + kingline[rank]) * 5;

      if (rank == RANK_1)
        kingscore.mg += 15;

      if (file == FILE_E || file == FILE_D)
        kingscore.mg -= 40;

      kingscore.eg += (Knightline[rank] + Knightline[file]) * 12;

      kingscore.eg += rank * 5;

      pst[KING][s] = kingscore;

    }
  }

}
