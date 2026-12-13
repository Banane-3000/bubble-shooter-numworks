#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/game.h"
#include "../src/render.h"
uint16_t FB[320 * 240];
void eadk_display_push_rect(eadk_rect_t r, const eadk_color_t *p) { for (int y = 0; y < r.height; y++) memcpy(&FB[(r.y + y) * 320 + r.x], p + y * r.width, r.width * 2); }
void eadk_display_push_rect_uniform(eadk_rect_t r, eadk_color_t c) { for (int y = 0; y < r.height; y++) for (int x = 0; x < r.width; x++) FB[(r.y + y) * 320 + r.x + x] = c; }
static void dump(const char *n) { FILE *f = fopen(n, "wb"); fprintf(f, "P6\n320 240\n255\n"); for (int i = 0; i < 320 * 240; i++) { int c = FB[i]; fputc(((c >> 11) & 31) * 255 / 31, f); fputc(((c >> 5) & 63) * 255 / 63, f); fputc((c & 31) * 255 / 31, f); } fclose(f); }
int main(void) {
  static game_t g; game_seed(7); render_init();
  static const char *T[] = {"JOUER", "RECORDS", "AIDE", "QUITTER"};
  render_menu("BUBBLE SHOOTER", NULL, T, 4, 0, 1, 40); dump("s_title.ppm");
  { static const char *M[] = {"FACILE","NORMAL","DIFFICILE","INFINI"}; render_menu("MODE","CHOISIS TA DIFFICULTE",M,4,1,0,40); dump("s_mode.ppm"); }
  game_start(&g, 1, 1, 0); g.angle = 18; render_game(&g, 10); dump("s_game.ppm");
  g.angle = 25; game_fire(&g); for (int i = 0; i < 400 && game_busy(&g) && !g.shot_pending; i++) { game_update(&g, 8); if (i == 6) { render_game(&g, 12); dump("s_fly.ppm"); } }
  for (int i = 0; i < 3; i++) { game_update(&g, 8); }
  render_game(&g, 30); dump("s_pop.ppm");
  render_help(0); dump("s_help0.ppm"); render_help(1); dump("s_help1.ppm"); render_help(2); dump("s_help2.ppm");
  int b[4] = {120, 4500, 0, 99}; render_records(b, 0); dump("s_rec.ppm");
  return 0;
}
