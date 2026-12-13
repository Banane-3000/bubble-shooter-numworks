/* Verifie que le rendu partiel donne EXACTEMENT la meme image que le rendu complet */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/game.h"
#include "../src/render.h"
static uint16_t FB[320 * 240], SNAP[320 * 240]; static long pushed;
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *p) { pushed += (long)r.width * r.height; for (int y = 0; y < r.height; y++) memcpy(&FB[(r.y + y) * 320 + r.x], p + y * r.width, r.width * 2); }
void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) { (void)r; (void)c; }
int main(void) {
  static game_t g; game_seed(99); srand(5); render_init(); game_start(&g, 1, 1, 0);
  long bad = 0, frames = 0, shots = 0, partial = 0; int tick = 0;
  for (int f = 0; f < 6000; f++) {
    tick++;
    if (!game_busy(&g) && !g.shot_pending) { if (rand() % 20 == 0) game_fire(&g); else if (rand() % 3 == 0) { g.angle += (rand() % 3) - 1; if (g.angle < 0) g.angle = 0; if (g.angle > ANGLES - 1) g.angle = ANGLES - 1; } }
    game_update(&g, 8);
    if (!game_busy(&g) && g.shot_pending) { game_finish_shot(&g); shots++; }
    if (g.over || g.won) { game_start(&g, rand() % 4, 1, 0); }
    pushed = 0; render_game(&g, tick); if (pushed < 320 * 240) partial++;
    memcpy(SNAP, FB, sizeof FB);
    render_force_full(); render_game(&g, tick);
    if (memcmp(SNAP, FB, sizeof FB)) { bad++; int ys=999,ye=-1,xs=999,xe=-1; for(int i=0;i<320*240;i++) if(SNAP[i]!=FB[i]){int y=i/320,x=i%320; if(y<ys)ys=y; if(y>ye)ye=y; if(x<xs)xs=x; if(x>xe)xe=x;} printf("f=%d diff x[%d..%d] y[%d..%d] fly=%d pops=%d spark=%d bonus=%d shake=%d\n", f,xs,xe,ys,ye,g.flying,0,g.spark_t,g.bonus_t,g.shake); }
    frames++;
  }
  printf("frames=%ld shots=%ld partial_frames=%ld MISMATCH=%ld\n", frames, shots, partial, bad);
  return bad != 0;
}
