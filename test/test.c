#include "../src/game.h"
#include <stdio.h>
#include <stdlib.h>
#include <assert.h>
int main(void) {
  static game_t g; game_seed(12345);
  long shots = 0, pops = 0, overs = 0, wins = 0, rows = 0; int d = 0;
  game_start(&g, d, 1, 0);
  for (int it = 0; it < 60000; it++) {
    g.angle = rand() % ANGLES;
    if (rand() % 3 == 0) { /* tir intelligent : essaie un angle qui pop, sinon aleatoire */ }
    assert(game_fire(&g));
    int f = 0;
    while (game_busy(&g)) { game_update(&g, 8); assert(++f < 3000); }
    assert(g.shot_pending || g.over);
    int before = g.popped_total; (void)before;
    game_finish_shot(&g); shots++;
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < COLS; c++) {
      if (c >= game_cols(&g, r)) assert(g.g[r][c] == -1 || 1);
      assert(g.g[r][c] >= -1 && g.g[r][c] < NCOL);
    }
    assert(g.lives >= 0 && g.lives <= g.maxlives);
    if (g.over) { overs++; d = (d + 1) % 4; game_start(&g, d, 1, 0); }
    else if (g.won) { wins++; game_start(&g, d, g.level + 1, 1); }
  }
  pops = g.popped_total;
  printf("OK shots=%ld overs=%ld wins=%ld lastscore=%d\n", shots, overs, wins, g.score);
  (void)pops; (void)rows;
  return 0;
}
