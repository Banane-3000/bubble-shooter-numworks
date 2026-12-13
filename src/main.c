#include <stddef.h>
#include "eadk.h"
#include "game.h"
#include "render.h"

const char eadk_app_name[] __attribute__((section(".rodata.eadk_app_name"))) = "Bubble";
const uint32_t eadk_api_level __attribute__((section(".rodata.eadk_api_level"))) = 0;

typedef enum { S_TITLE, S_MODE, S_RECORDS, S_HELP, S_PLAY, S_PAUSE, S_OVER, S_WIN } state_t;

static game_t G;
static int best[4];
static uint64_t prev;
static uint64_t last_ms;

static bool pressed(uint64_t ks, eadk_key_t k) { return eadk_keyboard_key_down(ks, k) && !eadk_keyboard_key_down(prev, k); }

static void score_str(char *out, int v) {
  const char *p = "SCORE "; int i = 0, n = 0; char t[12];
  while (*p) out[i++] = *p++;
  if (!v) t[n++] = '0';
  while (v > 0) { t[n++] = (char)('0' + v % 10); v /= 10; }
  while (n) out[i++] = t[--n];
  out[i] = 0;
}

/* renvoie l'index valide par OK, -1 = Back, -2 = rien */
static int menu_nav(uint64_t ks, int *sel, int n) {
  if (pressed(ks, eadk_key_down)) *sel = (*sel + 1) % n;
  if (pressed(ks, eadk_key_up)) *sel = (*sel + n - 1) % n;
  if (pressed(ks, eadk_key_ok) || pressed(ks, eadk_key_exe) || pressed(ks, eadk_key_five)) return *sel;
  if (pressed(ks, eadk_key_back)) return -1;
  return -2;
}

int main(int argc, char *argv[]) {
  (void)argc; (void)argv;
  static const char *TITLE[] = {"JOUER", "RECORDS", "AIDE", "QUITTER"};
  static const char *MODE[] = {"FACILE", "NORMAL", "DIFFICILE", "INFINI"};
  static const char *PAUSE[] = {"REPRENDRE", "RECOMMENCER", "MENU"};
  static const char *OVER[] = {"REJOUER", "MENU"};
  static const char *WIN[] = {"NIVEAU SUIVANT", "MENU"};
  state_t st = S_TITLE; int sel = 0, diff = 1, tick = 0, r; char sub[24];
  render_init();
  game_seed((uint32_t)eadk_timing_millis() | 1);
  prev = eadk_keyboard_scan();
  last_ms = eadk_timing_millis();
  int aim_rem = 0, held = 0, step_acc = 0, hp = 0;

  while (true) {
    uint64_t ks = eadk_keyboard_scan();
    uint64_t now = eadk_timing_millis();
    int dt = (int)(now - last_ms); last_ms = now;
    if (dt < 1) { dt = 1; }
    if (dt > 80) { dt = 80; }   /* temps reel : vitesse independante des FPS */
    tick++;
    switch (st) {
      case S_TITLE:
        r = menu_nav(ks, &sel, 4);
        render_menu("BUBBLE SHOOTER", NULL, TITLE, 4, sel, 1, tick);
        if (r == 0) { st = S_MODE; sel = diff; }
        else if (r == 1) st = S_RECORDS;
        else if (r == 2) { st = S_HELP; hp = 0; }
        else if (r == 3) {
          /* Quitter : attendre le relachement des touches, sinon la calculatrice relance l'appli
             (la touche OK est encore enfoncee quand on retourne au menu Apps). */
          eadk_display_push_rect_uniform((eadk_rect_t){0, 0, 320, 240}, 0);
          while (eadk_keyboard_scan() != 0) eadk_timing_msleep(10);
          eadk_timing_msleep(150);
          return 0;
        }
        break;
      case S_MODE:
        r = menu_nav(ks, &sel, 4);
        render_menu("MODE", "CHOISIS TA DIFFICULTE", MODE, 4, sel, 0, tick);
        if (r >= 0) { diff = r; game_start(&G, diff, 1, 0); st = S_PLAY; }
        else if (r == -1) { st = S_TITLE; sel = 0; }
        break;
      case S_RECORDS:
        render_records(best, tick);
        if (pressed(ks, eadk_key_back) || pressed(ks, eadk_key_ok)) { st = S_TITLE; sel = 0; }
        break;
      case S_HELP:
        render_help(hp);
        if (pressed(ks, eadk_key_back)) { st = S_TITLE; sel = 0; }
        else if (pressed(ks, eadk_key_ok) || pressed(ks, eadk_key_exe) || pressed(ks, eadk_key_five) || pressed(ks, eadk_key_right) || pressed(ks, eadk_key_six)) {
          if (++hp > 2) { st = S_TITLE; sel = 0; }
        } else if ((pressed(ks, eadk_key_left) || pressed(ks, eadk_key_four)) && hp > 0) hp--;
        break;
      case S_PLAY:
        if (pressed(ks, eadk_key_back)) { st = S_PAUSE; sel = 0; break; }
        {
          bool l = eadk_keyboard_key_down(ks, eadk_key_left) || eadk_keyboard_key_down(ks, eadk_key_four);
          bool rr = eadk_keyboard_key_down(ks, eadk_key_right) || eadk_keyboard_key_down(ks, eadk_key_six);
          if (l != rr) {                       /* rotation continue : lente au debut, accelere si on maintient */
            int rate = 20 + held / 22; if (rate > 70) rate = 70;     /* crans par seconde (1 cran = 1,5 deg) */
            held += dt;
            aim_rem += rate * dt;
            int step = aim_rem / 1000; aim_rem %= 1000;
            G.angle += l ? step : -step;
            if (G.angle < 0) G.angle = 0;
            if (G.angle > ANGLES - 1) G.angle = ANGLES - 1;
          } else held = 0;                     /* relache : la vitesse repart de zero (le reste de cran est conserve) */
        }
        if (pressed(ks, eadk_key_ok) || pressed(ks, eadk_key_exe) || pressed(ks, eadk_key_five)) game_fire(&G);
        { step_acc += dt * 26; int steps = step_acc / 100; step_acc %= 100; if (steps > 14) steps = 14; game_update(&G, steps); } /* ~520 px/s */
        if (!game_busy(&G) && G.shot_pending) game_finish_shot(&G);
        if (G.score > best[diff]) best[diff] = G.score;
        render_game(&G, tick);
        if (!game_busy(&G) && G.over) { st = S_OVER; sel = 0; }
        else if (!game_busy(&G) && G.won) { st = S_WIN; sel = 0; }
        break;
      case S_PAUSE:
        r = menu_nav(ks, &sel, 3);
        render_menu("PAUSE", NULL, PAUSE, 3, sel, 0, tick);
        if (r == 0 || r == -1) st = S_PLAY;
        else if (r == 1) { game_start(&G, diff, 1, 0); st = S_PLAY; }
        else if (r == 2) { st = S_TITLE; sel = 0; }
        break;
      case S_OVER:
        score_str(sub, G.score);
        r = menu_nav(ks, &sel, 2);
        render_menu("PERDU", sub, OVER, 2, sel, 0, tick);
        if (r == 0) { game_start(&G, diff, 1, 0); st = S_PLAY; }
        else if (r == 1 || r == -1) { st = S_TITLE; sel = 0; }
        break;
      case S_WIN:
        score_str(sub, G.score);
        r = menu_nav(ks, &sel, 2);
        render_menu("NIVEAU REUSSI", sub, WIN, 2, sel, 0, tick);
        if (r == 0) { game_start(&G, diff, G.level + 1, 1); st = S_PLAY; }
        else if (r == 1 || r == -1) { st = S_TITLE; sel = 0; }
        break;
    }
    prev = ks;
    eadk_display_wait_for_vblank();
  }
}
