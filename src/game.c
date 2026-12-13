#include "game.h"
#include <string.h>
#include "game_tables.h"

static uint32_t rs = 2463534242u;
static uint32_t ver_counter = 1;
#define BUMP(g) ((g)->ver = ++ver_counter)
void game_seed(uint32_t s) { rs = s ? s : 88172645u; }
static int rnd(int n) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return (int)(rs % (uint32_t)n); }

int game_cols(const game_t *g, int r) { return ((r + g->par) & 1) ? COLS - 1 : COLS; }

void game_cell_xy(const game_t *g, int r, int c, int *x, int *y) {
  *x = FX + BR + c * D + (((r + g->par) & 1) ? BR : 0);
  *y = FY + BR + r * RH;
}

/* 6 voisins hexagonaux */
static int neighbors(const game_t *g, int r, int c, int o[6][2]) {
  int p = (r + g->par) & 1, n = 0;
  int cand[6][2] = {{r, c - 1}, {r, c + 1}, {r - 1, c - 1 + p}, {r - 1, c + p}, {r + 1, c - 1 + p}, {r + 1, c + p}};
  for (int i = 0; i < 6; i++) {
    int rr = cand[i][0], cc = cand[i][1];
    if (rr < 0 || rr >= ROWS || cc < 0 || cc >= game_cols(g, rr)) continue;
    o[n][0] = rr; o[n][1] = cc; n++;
  }
  return n;
}

static bool color_present(const game_t *g, int col) {
  for (int r = 0; r < ROWS; r++) for (int c = 0; c < game_cols(g, r); c++) if (g->g[r][c] == col) return true;
  return false;
}

static int pick_color(const game_t *g) {
  int list[NCOL], n = 0;
  for (int i = 0; i < g->ncolors; i++) if (color_present(g, i)) list[n++] = i;
  return n ? list[rnd(n)] : rnd(g->ncolors);
}

static void fill_rows(game_t *g, int rows) {
  BUMP(g);
  for (int r = 0; r < rows; r++) for (int c = 0; c < game_cols(g, r); c++) g->g[r][c] = (int8_t)rnd(g->ncolors);
}

static void params(game_t *g) {
  static const uint8_t col[4] = {4, 5, 6, 5}, lives[4] = {6, 5, 4, 5};
  int d = g->difficulty, lv = g->level;
  g->ncolors = col[d] + ((lv >= 4 && col[d] < 6) ? 1 : 0);
  g->maxlives = lives[d] - ((lv >= 3 && lives[d] > 2) ? 1 : 0);
}
static int init_rows(const game_t *g) {
  static const uint8_t rows[4] = {4, 5, 6, 4};
  int n = rows[g->difficulty] + (g->level - 1);
  return n > 8 ? 8 : n;
}

void game_start(game_t *g, int difficulty, int level, int keep_score) {
  int sc = keep_score ? g->score : 0, pt = keep_score ? g->popped_total : 0;
  memset(g, 0, sizeof(*g));
  g->difficulty = difficulty; g->level = level; g->score = sc; g->popped_total = pt;
  memset(g->g, -1, sizeof(g->g)); BUMP(g);
  params(g);
  g->lives = g->maxlives;
  fill_rows(g, init_rows(g));
  g->cur = pick_color(g); g->next = pick_color(g);
  g->angle = ANGLES / 2; g->mult = 1;
}

static void add_row(game_t *g) {
  BUMP(g);
  for (int r = ROWS - 1; r > 0; r--) memcpy(g->g[r], g->g[r - 1], COLS);
  g->par ^= 1;
  memset(g->g[0], -1, COLS);
  for (int c = 0; c < game_cols(g, 0); c++) g->g[0][c] = (int8_t)rnd(g->ncolors);
}

static void add_pop(game_t *g, int x, int y, int col) {
  for (int i = 0; i < MAXANIM; i++) if (g->pop[i].t == 0) { g->pop[i] = (pop_t){x, y, (int8_t)col, 1}; return; }
}
static void add_fall(game_t *g, int x, int y, int col) {
  for (int i = 0; i < MAXANIM; i++) if (!g->fall[i].active) { g->fall[i] = (fall_t){x, y, (int16_t)(-4 - rnd(3)), (int8_t)(rnd(5) - 2), (int8_t)col, true}; return; }
}

/* Place la bulle, detecte groupe >=3, puis bulles flottantes */
static void resolve(game_t *g, int r0, int c0) {
  uint8_t mark[ROWS][COLS];
  int16_t q[ROWS * COLS][2];
  int head = 0, tail = 0, col = g->g[r0][c0], o[6][2];
  memset(mark, 0, sizeof(mark));
  q[tail][0] = r0; q[tail][1] = c0; tail++; mark[r0][c0] = 1;
  while (head < tail) {
    int r = q[head][0], c = q[head][1]; head++;
    int n = neighbors(g, r, c, o);
    for (int i = 0; i < n; i++) {
      int rr = o[i][0], cc = o[i][1];
      if (!mark[rr][cc] && g->g[rr][cc] == col) { mark[rr][cc] = 1; q[tail][0] = rr; q[tail][1] = cc; tail++; }
    }
  }
  int popped = 0, fell = 0, pts = 0;
  if (tail >= 3) {
    for (int i = 0; i < tail; i++) {
      int x, y; game_cell_xy(g, q[i][0], q[i][1], &x, &y);
      add_pop(g, x, y, col); g->g[q[i][0]][q[i][1]] = -1;
    }
    popped = tail;
    pts = 10 * popped + (popped > 3 ? 5 * (popped - 3) * (popped - 3) : 0);
    g->combo++; g->mult = 1 + (g->combo - 1) / 2; if (g->mult > 4) g->mult = 4;
    /* bulles rattachees au plafond */
    memset(mark, 0, sizeof(mark)); head = tail = 0;
    for (int c = 0; c < game_cols(g, 0); c++) if (g->g[0][c] >= 0) { mark[0][c] = 1; q[tail][0] = 0; q[tail][1] = c; tail++; }
    while (head < tail) {
      int r = q[head][0], c = q[head][1]; head++;
      int n = neighbors(g, r, c, o);
      for (int i = 0; i < n; i++) {
        int rr = o[i][0], cc = o[i][1];
        if (!mark[rr][cc] && g->g[rr][cc] >= 0) { mark[rr][cc] = 1; q[tail][0] = rr; q[tail][1] = cc; tail++; }
      }
    }
    for (int r = 0; r < ROWS; r++) for (int c = 0; c < game_cols(g, r); c++)
      if (g->g[r][c] >= 0 && !mark[r][c]) {
        int x, y; game_cell_xy(g, r, c, &x, &y);
        add_fall(g, x, y, g->g[r][c]); g->g[r][c] = -1; fell++;
      }
    pts += 20 * fell + (fell > 3 ? 10 * (fell - 3) : 0);
    pts *= g->mult;
    g->score += pts; g->popped_total += popped + fell;
    int bx, by; game_cell_xy(g, r0, c0, &bx, &by);
    g->bonus = pts; g->bonus_x = bx; g->bonus_y = by; g->bonus_t = 30;
  } else {
    g->combo = 0; g->mult = 1;
    /* tir rate : consomme une passe, sinon nouvelle rangee */
    if (g->lives > 0) g->lives--; else { g->pending_row = true; g->lives = g->maxlives; }
  }
  g->shake = popped >= 6 ? 6 : 0;
  g->shot_pending = true;
}

static bool find_cell(const game_t *g, int x, int y, int *br, int *bc) {
  int bd = 1 << 30; *br = -1; *bc = -1;
  for (int r = 0; r < ROWS; r++) for (int c = 0; c < game_cols(g, r); c++) {
    if (g->g[r][c] >= 0) continue;
    int cx, cy; game_cell_xy(g, r, c, &cx, &cy);
    int d = (x - cx) * (x - cx) + (y - cy) * (y - cy);
    if (d < bd) { bd = d; *br = r; *bc = c; }
  }
  return *br >= 0;
}

static void land(game_t *g) {
  int x = g->fx >> 8, y = g->fy >> 8, br, bc;
  g->flying = false; BUMP(g);
  if (!find_cell(g, x, y, &br, &bc)) { g->over = true; return; }
  { int ix, iy; game_cell_xy(g, br, bc, &ix, &iy); g->imp_x = ix; g->imp_y = iy; g->imp_t = 1; }
  g->g[br][bc] = (int8_t)g->cur;
  resolve(g, br, bc);
}

static bool hits_bubble(const game_t *g, int x, int y) {
  for (int r = 0; r < ROWS; r++) for (int c = 0; c < game_cols(g, r); c++) {
    if (g->g[r][c] < 0) continue;
    int cx, cy; game_cell_xy(g, r, c, &cx, &cy);
    int dx = x - cx, dy = y - cy;
    if (dx * dx + dy * dy < 18 * 18) return true;
  }
  return false;
}

int game_preview(const game_t *g, int16_t pts[][2], int max, int *tx, int *ty) {
  int fx = PIVOT_X << 8, fy = PIVOT_Y << 8, vx = COS_T[g->angle] * 2, vy = -SIN_T[g->angle] * 2, n = 0, acc = 0, x = PIVOT_X, y = PIVOT_Y;
  for (int step = 0; step < 600; step++) {
    fx += vx; fy += vy;
    x = fx >> 8; y = fy >> 8;
    if (x <= FX + BR) { fx = (FX + BR) << 8; if (vx < 0) vx = -vx; }
    else if (x >= FX + FW - BR) { fx = (FX + FW - BR) << 8; if (vx > 0) vx = -vx; }
    x = fx >> 8;
    if (y <= FY + BR || hits_bubble(g, x, y)) break;
    acc += 2;
    if (acc >= 16 && step > 14 && n < max) { pts[n][0] = (int16_t)x; pts[n][1] = (int16_t)y; n++; acc = 0; }
  }
  int br, bc; *tx = *ty = -1;
  if (find_cell(g, x, y, &br, &bc)) game_cell_xy(g, br, bc, tx, ty);
  return n;
}

bool game_busy(const game_t *g) {
  if (g->flying) return true;
  for (int i = 0; i < MAXANIM; i++) if (g->pop[i].t || g->fall[i].active) return true;
  return false;
}

bool game_fire(game_t *g) {
  if (game_busy(g) || g->shot_pending || g->over || g->won) return false;
  g->fx = PIVOT_X << 8; g->fy = PIVOT_Y << 8;
  g->fvx = COS_T[g->angle] * 2; g->fvy = -SIN_T[g->angle] * 2; /* 2 px par sous-pas */
  g->flying = true; g->recoil = 6;
  return true;
}

void game_update(game_t *g, int steps) {
  for (int s = 0; s < steps && g->flying; s++) {
    g->fx += g->fvx; g->fy += g->fvy;
    int x = g->fx >> 8, y = g->fy >> 8;
    if (x <= FX + BR) { g->fx = (FX + BR) << 8; if (g->fvx < 0) g->fvx = -g->fvx; g->spark_x = FX; g->spark_y = y; g->spark_t = 6; }
    else if (x >= FX + FW - BR) { g->fx = (FX + FW - BR) << 8; if (g->fvx > 0) g->fvx = -g->fvx; g->spark_x = FX + FW; g->spark_y = y; g->spark_t = 6; }
    x = g->fx >> 8;
    if (y <= FY + BR) { land(g); break; }
    for (int r = 0; r < ROWS && g->flying; r++) for (int c = 0; c < game_cols(g, r); c++) {
      if (g->g[r][c] < 0) continue;
      int cx, cy; game_cell_xy(g, r, c, &cx, &cy);
      int dx = x - cx, dy = y - cy;
      if (dx * dx + dy * dy < 18 * 18) { land(g); break; }
    }
  }
  for (int i = 0; i < MAXANIM; i++) {
    if (g->pop[i].t) { if (++g->pop[i].t > 9) g->pop[i].t = 0; }
    if (g->fall[i].active) {
      g->fall[i].y += g->fall[i].vy; g->fall[i].x += g->fall[i].vx; g->fall[i].vy += 1;
      if (g->fall[i].y > 250) g->fall[i].active = false;
    }
  }
  if (g->spark_t) g->spark_t--;
  if (g->imp_t && ++g->imp_t > 7) g->imp_t = 0;
  if (g->recoil) g->recoil--;
  if (g->shake) g->shake--;
  if (g->bonus_t) { g->bonus_t--; g->bonus_y--; }
}

void game_finish_shot(game_t *g) {
  g->shot_pending = false;
  if (g->over) return;
  if (g->pending_row) { add_row(g); g->pending_row = false; }
  int total = 0;
  for (int r = 0; r < ROWS; r++) for (int c = 0; c < game_cols(g, r); c++) if (g->g[r][c] >= 0) {
    total++; if (r >= LOSE_ROW) g->over = true;
  }
  if (g->over) return;
  if (total == 0) {
    if (g->difficulty == 3) { g->score += 500; fill_rows(g, 4); } /* mode infini : on recharge */
    else { g->score += 200 * g->level; g->won = true; return; }
  }
  g->cur = g->next;
  if (!color_present(g, g->cur)) g->cur = pick_color(g);
  g->next = pick_color(g);
}
