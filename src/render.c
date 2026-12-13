/* Rendu logiciel par bandes de 16 lignes, avec zones sales (x et y) :
   on ne recompose et n'envoie a l'ecran que ce qui a change.
   Police : Poppins Bold (SIL OFL 1.1), glyphes lisses precalcules en flash. */
#include "render.h"
#include <string.h>
#include <stdint.h>
#include "game_tables.h"
#include "font_data.h"

#define SW 320
#define SHT 16
#define NSTRIP 15
#define SCR_H 240
typedef uint16_t u16;

static u16 sb[SW * SHT];
static int sy, ox, oy, cx0, cx1, stride;     /* bande courante, secousse, clip x */
static u16 spr[7][D * D];
static uint8_t salpha[D * D];
#define ROWP(yy) (sb + ((yy) - sy) * stride - cx0)

static inline u16 P(int r, int g, int b) { return (u16)(((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3)); }
static const uint8_t BASE[7][3] = {{235, 45, 55}, {55, 110, 250}, {50, 200, 85}, {250, 220, 45}, {170, 70, 225}, {255, 145, 35}, {200, 205, 220}};
static int isqrt(int v) { int r = 0, b = 1 << 28; if (v <= 0) return 0; while (b > v) b >>= 2; while (b) { if (v >= r + b) { v -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; } return r; }
static inline int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
static inline u16 mix(u16 d, u16 s, int a) {
  int dr = d >> 11, dg = (d >> 5) & 63, db = d & 31, sr = s >> 11, sg = (s >> 5) & 63, sbl = s & 31;
  dr += ((sr - dr) * a) >> 8; dg += ((sg - dg) * a) >> 8; db += ((sbl - db) * a) >> 8;
  return (u16)((dr << 11) | (dg << 5) | db);
}
static u16 baseC(int k) { return P(BASE[k][0], BASE[k][1], BASE[k][2]); }
static u16 lighter_(int k, int a) { return mix(baseC(k), P(255, 255, 255), a); }

/* ---- sprites spheres ---- */
void render_init(void) {
  for (int k = 0; k < 7; k++) for (int y = 0; y < D; y++) for (int x = 0; x < D; x++) {
    int cx = 2 * x - 19, cy = 2 * y - 19, d2 = cx * cx + cy * cy, dd = isqrt(d2 * 64);
    int a = clampi((156 - dd) * 255 / 12, 0, 255);
    salpha[y * D + x] = (uint8_t)a;
    if (!a) { spr[k][y * D + x] = 0; continue; }
    int nx = cx * 256 / 19, ny = cy * 256 / 19, nzz = 65536 - nx * nx - ny * ny, nz = nzz > 0 ? isqrt(nzz) : 0;
    int diff = (nx * -90 + ny * -120 + nz * 200) / 250; if (diff < 0) diff = 0;
    int lum = 62 + diff * 150 / 256;
    lum = lum * (110 + nz * 50 / 256) / 160;
    int bounce = 0; { int ex = nx + 150, ey = ny + 170, e2 = ex * ex + ey * ey; if (e2 < 40000) bounce = (40000 - e2) * 40 / 40000; }
    int r = BASE[k][0] * lum / 150 + bounce, g = BASE[k][1] * lum / 150 + bounce, b = BASE[k][2] * lum / 150 + bounce;
    if (dd > 128) { int f = 100 - (dd - 128) * 3; if (f < 55) f = 55; r = r * f / 100; g = g * f / 100; b = b * f / 100; }
    int sx = cx + 7, sy2 = cy + 8, s2 = sx * sx + sy2 * sy2;
    if (s2 < 34) { int m = (34 - s2) * 255 / 34; r += (255 - r) * m / 255; g += (255 - g) * m / 255; b += (255 - b) * m / 255; }
    int tx = cx - 4, ty = cy - 9, t2 = tx * tx + ty * ty;
    if (t2 < 14) { int m = (14 - t2) * 110 / 14; r += (255 - r) * m / 255; g += (255 - g) * m / 255; b += (255 - b) * m / 255; }
    spr[k][y * D + x] = P(clampi(r, 0, 255), clampi(g, 0, 255), clampi(b, 0, 255));
  }
}

/* ---- primitives (clippees bande + x) ---- */
static void p_rect(int x, int y, int w, int h, u16 c, int a) {
  x += ox; y += oy;
  int x0 = clampi(x, cx0, cx1), x1 = clampi(x + w, cx0, cx1), y0 = clampi(y, sy, sy + SHT), y1 = clampi(y + h, sy, sy + SHT);
  for (int yy = y0; yy < y1; yy++) { u16 *p = ROWP(yy); for (int xx = x0; xx < x1; xx++) p[xx] = a >= 255 ? c : mix(p[xx], c, a); }
}
static void p_vgrad(int y, int h, u16 c1, u16 c2) {      /* degrade tramé : pas de bandes visibles */
  static const uint8_t T[4] = {0, 5, 7, 2};
  int r1 = (c1 >> 11) << 3, g1 = ((c1 >> 5) & 63) << 2, b1 = (c1 & 31) << 3, r2 = (c2 >> 11) << 3, g2 = ((c2 >> 5) & 63) << 2, b2 = (c2 & 31) << 3;
  for (int yy = clampi(y, sy, sy + SHT); yy < clampi(y + h, sy, sy + SHT); yy++) {
    int t = (yy - y) * 256 / (h > 1 ? h - 1 : 1), r = r1 + ((r2 - r1) * t >> 8), g = g1 + ((g2 - g1) * t >> 8), b = b1 + ((b2 - b1) * t >> 8);
    u16 *p = ROWP(yy);
    for (int xx = cx0; xx < cx1; xx++) {
      int d = T[(xx & 1) | ((yy & 1) << 1)];
      int rr = r + d, gg = g + (d >> 1), bb = b + d;
      p[xx] = (u16)(((rr > 255 ? 255 : rr) & 0xF8) << 8 | ((gg > 255 ? 255 : gg) & 0xFC) << 3 | (bb > 255 ? 255 : bb) >> 3);
    }
  }
}
static void p_circle(int cx, int cy, int r, u16 c, int a) {
  cx += ox; cy += oy;
  for (int yy = clampi(cy - r, sy, sy + SHT); yy < clampi(cy + r + 1, sy, sy + SHT); yy++) {
    int dy = yy - cy, hw = isqrt(r * r + r - dy * dy);
    int x0 = clampi(cx - hw, cx0, cx1), x1 = clampi(cx + hw + 1, cx0, cx1); u16 *p = ROWP(yy);
    for (int xx = x0; xx < x1; xx++) p[xx] = a >= 255 ? c : mix(p[xx], c, a);
  }
}
static void p_ring(int cx, int cy, int ro, int th, u16 c, int a) {
  cx += ox; cy += oy; int ri = ro - th;
  for (int yy = clampi(cy - ro, sy, sy + SHT); yy < clampi(cy + ro + 1, sy, sy + SHT); yy++) {
    int dy = yy - cy, ho = isqrt(ro * ro - dy * dy), hi = (ri > 0 && ri * ri - dy * dy > 0) ? isqrt(ri * ri - dy * dy) : -1; u16 *p = ROWP(yy);
    if (cx + ho < cx0 || cx - ho >= cx1) continue;      /* anneau entierement hors du clip */
    for (int xx = clampi(cx - ho, cx0, cx1); xx <= clampi(cx + ho, cx0, cx1 - 1); xx++) { int dx = xx - cx; if (hi >= 0 && dx > -hi && dx < hi) continue; p[xx] = mix(p[xx], c, a); }
  }
}
/* rectangle arrondi, degrade vertical c1->c2 */
static void p_rrect(int x, int y, int w, int h, int r, u16 c1, u16 c2, int a) {
  for (int yy = clampi(y, sy, sy + SHT); yy < clampi(y + h, sy, sy + SHT); yy++) {
    int dy = yy - y, t = dy < r ? r - dy : (dy >= h - r ? dy - (h - r) + 1 : 0), inset = 0;
    if (t) { int d2 = 2 * t - 1; inset = r - isqrt(4 * r * r - d2 * d2) / 2; }
    u16 c = c1 == c2 ? c1 : mix(c1, c2, dy * 255 / (h > 1 ? h - 1 : 1)), *p = ROWP(yy);
    for (int xx = clampi(x + inset, cx0, cx1); xx < clampi(x + w - inset, cx0, cx1); xx++) p[xx] = a >= 255 ? c : mix(p[xx], c, a);
  }
}
static void p_bubble_a(int cx, int cy, int k, bool shadow, int ga) {
  if (shadow) p_circle(cx + 2, cy + 3, BR - 1, P(0, 0, 20), 90 * ga / 255);
  int x0 = cx - BR + ox, y0 = cy - BR + oy;
  for (int j = 0; j < D; j++) {
    int yy = y0 + j; if (yy < sy || yy >= sy + SHT) continue;
    u16 *p = ROWP(yy);
    for (int i = 0; i < D; i++) {
      int xx = x0 + i; if (xx < cx0 || xx >= cx1) continue;
      int a = salpha[j * D + i] * ga / 255; if (!a) continue;
      p[xx] = a >= 255 ? spr[k][j * D + i] : mix(p[xx], spr[k][j * D + i], a);
    }
  }
}
static void p_bubble(int cx, int cy, int k, bool shadow) { p_bubble_a(cx, cy, k, shadow, 255); }

/* ---- texte lisse ---- */
enum { FS, FM, FL, FXL };
typedef struct { const glyph_t *g; const uint8_t *d; int cap; } fnt_t;
static const fnt_t FN[4] = {{G_S, D_S, CAP_S}, {G_M, D_M, CAP_M}, {G_L, D_L, CAP_L}, {G_X, D_X, CAP_X}};
static int gidx(char c) {
  if (c >= 'a' && c <= 'z') c = (char)(c - 32);
  for (int i = 0; FONT_CHARS[i]; i++) if (FONT_CHARS[i] == c) return i;
  for (int i = 0; FONT_CHARS[i]; i++) if (FONT_CHARS[i] == '?') return i;
  return 0;
}
static int text_w(const char *s, int f) { int w = 0; for (; *s; s++) w += FN[f].g[gidx(*s)].adv; return w; }
static void gl_pass(const char *s, int x, int y, int f, u16 c1, u16 c2, int a) {
  const fnt_t *F = &FN[f]; int cap = F->cap;
  if (y + oy - 6 >= sy + SHT || y + oy + cap + 12 <= sy) return;
  for (; *s; s++) {
    const glyph_t *g = &F->g[gidx(*s)];
    for (int j = 0; j < g->h; j++) {
      int yy = y + oy + g->yo + j; if (yy < sy || yy >= sy + SHT) continue;
      u16 col = c1 == c2 ? c1 : mix(c1, c2, clampi((g->yo + j) * 255 / cap, 0, 255)), *p = ROWP(yy);
      const uint8_t *d = F->d + g->off + j * g->w;
      for (int i = 0; i < g->w; i++) {
        int xx = x + ox + g->xo + i; if (xx < cx0 || xx >= cx1) continue;
        int al = d[i] * a / 255; if (al) p[xx] = mix(p[xx], col, al);
      }
    }
    x += g->adv;
  }
}
static void text(const char *s, int x, int y, int f, u16 c1, u16 c2) {
  int sh = f < 2 ? 1 : (f == 2 ? 2 : 3);
  gl_pass(s, x + sh, y + sh, f, P(8, 4, 28), P(8, 4, 28), 150);
  gl_pass(s, x, y, f, c1, c2, 255);
}
static void textc(const char *s, int cx, int y, int f, u16 c1, u16 c2) { text(s, cx - text_w(s, f) / 2, y, f, c1, c2); }
static void itoa_(int v, char *o) { char t[12]; int n = 0, i = 0; if (v < 0) { o[i++] = '-'; v = -v; } if (!v) t[n++] = '0'; while (v) { t[n++] = (char)('0' + v % 10); v /= 10; } while (n) o[i++] = t[--n]; o[i] = 0; }

#define WHITE P(255, 255, 255)
#define LAV   P(205, 195, 250)
#define GOLD  P(255, 228, 95)
static void bg_all(void) { p_vgrad(0, SCR_H, P(26, 20, 66), P(72, 34, 124)); }

/* ---- scene de jeu ---- */
static int16_t pv[40][2]; static int pvn, pv_vis, pv_tx = -1, pv_ty = -1;
static void scene_game(const game_t *g) {
  char b[16]; static const int sh[8] = {3, -3, 2, -2, 1, -1, 1, 0};
  bg_all();
  p_rect(FX, FY, FW, SCR_H - FY, P(10, 8, 30), 120);
  for (int r = 0; r < LOSE_ROW; r++) for (int c = 0; c < game_cols(g, r); c++) if (g->g[r][c] < 0) { int x, y; game_cell_xy(g, r, c, &x, &y); p_rect(x - 1, y - 1, 2, 2, P(150, 130, 220), 70); }
  for (int x = FX + 4; x < FX + FW - 8; x += 14) p_rect(x, FY + LOSE_ROW * RH + 6, 8, 2, P(255, 70, 70), 230);
  p_rect(FX - 3, FY, 3, SCR_H - FY, P(170, 140, 255), 255); p_rect(FX + FW, FY, 3, SCR_H - FY, P(170, 140, 255), 255);
  p_rect(FX - 3, FY, 1, SCR_H - FY, P(240, 230, 255), 255);
  if (pv_vis) {
    for (int i = 0; i < pvn; i++) p_circle(pv[i][0], pv[i][1], 2, WHITE, 210 - i * 4);
    if (pv_tx >= 0) { p_circle(pv_tx, pv_ty, BR - 1, baseC(g->cur), 95); p_ring(pv_tx, pv_ty, BR, 2, lighter_(g->cur, 110), 235); }
  }
  ox = g->shake ? sh[g->shake & 7] * (g->shake > 3 ? 2 : 1) : 0; oy = g->shake ? sh[(g->shake + 3) & 7] : 0;
  for (int r = 0; r < ROWS; r++) for (int c = 0; c < game_cols(g, r); c++) if (g->g[r][c] >= 0) { int x, y; game_cell_xy(g, r, c, &x, &y); if (y + BR + 3 >= sy - 8 && y - BR <= sy + SHT + 8) p_bubble(x, y, g->g[r][c], true); }
  ox = oy = 0;
  for (int i = 0; i < MAXANIM; i++) if (g->fall[i].active) p_bubble(g->fall[i].x, g->fall[i].y, g->fall[i].color, false);
  if (g->imp_t) p_ring(g->imp_x, g->imp_y, 9 + g->imp_t * 3, 2, WHITE, 210 - g->imp_t * 30);
  for (int i = 0; i < MAXANIM; i++) if (g->pop[i].t) {
    int t = g->pop[i].t, x = g->pop[i].x, y = g->pop[i].y, k = g->pop[i].color, fade = 255 - t * 24;
    if (t <= 2) p_circle(x, y, BR + t * 2, WHITE, 230 - t * 70);
    p_ring(x, y, 6 + t * 3, 3, baseC(k), fade);
    static const int8_t ddx[8] = {1, 1, 0, -1, -1, -1, 0, 1}, ddy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    for (int q = 0; q < 8; q++) p_rect(x + ddx[q] * t * 4 - 1, y + ddy[q] * t * 4 - 1 + t * t / 3, 3, 3, (q & 1) ? WHITE : lighter_(k, 90), fade);
  }
  if (g->spark_t) { int x = g->spark_x, y = g->spark_y, d = 8 - g->spark_t; p_rect(x - d, y - 1, 2 * d, 2, WHITE, 255); p_rect(x - 1, y - d, 2, 2 * d, WHITE, 255); }
  /* canon */
  p_circle(PIVOT_X, 240, 28, P(40, 28, 90), 255); p_circle(PIVOT_X, 240, 25, P(95, 70, 160), 255); p_ring(PIVOT_X, 240, 25, 2, P(200, 180, 255), 255);
  { int len256 = (38 - g->recoil) * 256, dxv = COS_T[g->angle], dyv = -SIN_T[g->angle];
    for (int yy = clampi(PIVOT_Y - 48, sy, sy + SHT); yy < clampi(PIVOT_Y + 14, sy, sy + SHT); yy++) {
      u16 *p = ROWP(yy);
      for (int xx = clampi(PIVOT_X - 48, cx0, cx1); xx < clampi(PIVOT_X + 48, cx0, cx1); xx++) {
        int rx = xx - PIVOT_X, ry = yy - PIVOT_Y;
        int along = rx * dxv + ry * dyv, perp = rx * -dyv + ry * dxv, ap = perp < 0 ? -perp : perp;
        if (along < 0 || along > len256 || ap > 6 * 256 + 128) continue;
        int shd = 190 - ap * 70 / (6 * 256) + (perp < 0 ? 30 : 0) + (along > len256 - 5 * 256 ? 40 : 0);
        u16 col = P(shd * 7 / 10, shd * 4 / 10, shd);
        int a = ap > 6 * 256 - 128 ? (6 * 256 + 128 - ap) * 255 / 256 : 255;
        p[xx] = a >= 255 ? col : mix(p[xx], col, a);
      }
    }
  }
  if (g->flying) p_bubble(g->fx >> 8, g->fy >> 8, g->cur, true); else if (!g->over) p_bubble(PIVOT_X, PIVOT_Y, g->cur, true);
  if (g->bonus_t) { b[0] = '+'; itoa_(g->bonus, b + 1); textc(b, g->bonus_x, g->bonus_y - 8, FM, WHITE, GOLD); }
  /* panneaux lateraux */
  p_rect(0, FY, FX - 3, SCR_H - FY, P(24, 18, 56), 255); p_rect(FX + FW + 3, FY, SW - FX - FW - 3, SCR_H - FY, P(24, 18, 56), 255);
  textc("SUIV.", (FX - 3) / 2, FY + 6, FS, LAV, LAV);
  p_circle(19, FY + 50, 15, P(10, 8, 30), 255); p_ring(19, FY + 50, 15, 2, P(170, 140, 255), 255); p_bubble(19, FY + 50, g->next, true);
  textc("PASS", FX + FW + 3 + (SW - FX - FW - 3) / 2, FY + 6, FS, LAV, LAV);
  for (int i = 0; i < g->maxlives && i < 8; i++) { int y = FY + 34 + i * 23; if (i < g->lives) p_bubble(301, y, 6, true); else p_ring(301, y, 8, 2, P(110, 90, 170), 255); }
  /* barre haute */
  p_vgrad(0, FY, P(18, 12, 48), P(52, 32, 108)); p_rect(0, FY - 1, SW, 1, P(170, 140, 255), 255);
  text("SCORE", 8, 7, FS, LAV, LAV); itoa_(g->score, b); text(b, 8 + text_w("SCORE ", FS) + 4, 3, FM, GOLD, P(255, 170, 60));
  if (g->mult > 1) { char m[4] = {'X', (char)('0' + g->mult), 0}; text("COMBO", 150, 7, FS, P(255, 190, 90), P(255, 190, 90)); text(m, 150 + text_w("COMBO ", FS) + 4, 3, FM, WHITE, P(255, 150, 50)); }
  itoa_(g->level, b); text("NIV", 262, 7, FS, LAV, LAV); text(b, 262 + text_w("NIV ", FS) + 3, 3, FM, GOLD, P(255, 170, 60));
}

/* ---- menus ---- */
static void floating(int tick) {
  for (int i = 0; i < 14; i++) {
    int x = 14 + (i * 47) % 292, sp = 1 + i % 3, y = 270 - ((tick * sp + i * 53) % 310);
    p_bubble_a(x + ((tick + i * 9) / 10 % 2) * 2, y, i % 6, false, 200);
  }
}
static void scene_menu(const char *title, const char *sub, const char **items, int n, int sel, int big, int tick) {
  bg_all(); floating(tick);
  p_rect(0, 0, SW, SCR_H, P(10, 8, 30), 120);
  int y0;
  if (big) {
    const char *t1 = "BUBBLE", *t2 = "SHOOTER";
    int w1 = text_w(t1, FXL), w2 = text_w(t2, FXL), x1 = (SW - w1) / 2, x2 = (SW - w2) / 2;
    for (int i = 0; t1[i]; i++) { char s[2] = {t1[i], 0}; int bob = ((tick / 5 + i) & 7) < 4 ? 0 : 2; text(s, x1, 4 + bob, FXL, lighter_(i, 130), baseC(i)); x1 += FN[FXL].g[gidx(t1[i])].adv; }
    for (int i = 0; t2[i]; i++) { char s[2] = {t2[i], 0}; int bob = ((tick / 5 + i + 3) & 7) < 4 ? 0 : 2; text(s, x2, 44 + bob, FXL, lighter_((i + 3) % 6, 130), baseC((i + 3) % 6)); x2 += FN[FXL].g[gidx(t2[i])].adv; }
    if (sub) textc(sub, SW / 2, 90, FS, LAV, LAV);
    y0 = 104;
  } else {
    textc(title, SW / 2, 14, FL, P(255, 245, 170), P(255, 170, 60));
    if (sub) textc(sub, SW / 2, 52, FM, WHITE, LAV);
    y0 = 90;
  }
  for (int i = 0; i < n; i++) {
    int y = y0 + i * 29, w = 200, x = (SW - w) / 2;
    if (i == sel) {
      p_rrect(x - 2, y - 2, w + 4, 30, 10, WHITE, WHITE, 255);
      p_rrect(x, y, w, 26, 8, P(205, 100, 245), P(120, 44, 195), 255);
      p_bubble(x + 17, y + 13, (tick / 7) % 6, false);
      textc(items[i], SW / 2 + 8, y + 6, FM, WHITE, P(255, 235, 255));
    } else {
      p_rrect(x, y, w, 26, 8, P(100, 84, 185), P(100, 84, 185), 255); p_rrect(x + 1, y + 1, w - 2, 24, 7, P(32, 26, 78), P(24, 18, 60), 255);
      textc(items[i], SW / 2, y + 6, FM, P(190, 180, 238), P(190, 180, 238));
    }
  }
  if (big) textc("HAUT/BAS   OK", SW / 2, 226, FS, P(150, 140, 205), P(150, 140, 205));
}
static int help_page;
static void scene_help(void) {
  typedef struct { const char *head, *l1, *l2; } item_t;
  static const char *TITLES[3] = {"COMMANDES", "REGLES", "SCORE"};
  static const item_t P1[] = {{"FLECHES OU 4 / 6", "TOURNER LE CANON", "MAINTIENS POUR ALLER PLUS VITE"}, {"OK OU 5", "TIRER LA BULLE", 0}, {"BACK", "PAUSE OU RETOUR", 0}};
  static const item_t P2[] = {{"3 BULLES IDENTIQUES", "COLLE-EN 3 DE MEME COULEUR OU PLUS", "ELLES ECLATENT !"}, {"BULLES SANS PLAFOND", "CELLES QUI NE TIENNENT PLUS AU", "PLAFOND TOMBENT : BONUS"},
    {"PASSES : BULLES GRISES", "TIR RATE : UNE PASSE EN MOINS", "A 0 PASSE : UNE RANGEE DESCEND"}, {"LIGNE ROUGE", "NE LAISSE AUCUNE BULLE LA DEPASSER", 0}};
  static const item_t P3[] = {{"COMBOS", "ENCHAINE LES ECLATEMENTS", "MULTIPLICATEUR JUSQU A X4"}, {"FACILE / NORMAL / DIFFICILE", "PLUS DE COULEURS ET MOINS DE PASSES", 0},
    {"INFINI", "LA GRILLE SE RECHARGE SANS FIN", 0}, {"VICTOIRE", "VIDE TOUTE LA GRILLE : NIVEAU SUIVANT", 0}};
  const item_t *it = help_page == 0 ? P1 : (help_page == 1 ? P2 : P3);
  int n = help_page == 0 ? 3 : 4; char f[24] = "PAGE 1/3";
  bg_all(); p_rect(0, 0, SW, SCR_H, P(10, 8, 30), 110);
  textc(TITLES[help_page], SW / 2, 8, FL, P(255, 245, 170), P(255, 170, 60));
  p_rrect(8, 36, SW - 16, 186, 12, P(30, 24, 74), P(30, 24, 74), 225);
  for (int i = 0; i < n; i++) {
    int y = 42 + i * (n == 3 ? 58 : 45);
    text(it[i].head, 20, y, FM, GOLD, P(255, 190, 70));
    text(it[i].l1, 20, y + 19, FS, WHITE, WHITE);
    if (it[i].l2) text(it[i].l2, 20, y + 31, FS, LAV, LAV);
  }
  f[5] = (char)('1' + help_page);
  textc(f, 60, 227, FS, P(150, 140, 205), P(150, 140, 205));
  textc("OK : SUITE    BACK : SORTIR", 210, 227, FS, P(150, 140, 205), P(150, 140, 205));
}
static const int *BEST;
static void scene_records(void) {
  static const char *N4[4] = {"FACILE", "NORMAL", "DIFFICILE", "INFINI"}; char b[16];
  bg_all(); p_rect(0, 0, SW, SCR_H, P(10, 8, 30), 110);
  textc("RECORDS", SW / 2, 12, FL, P(255, 245, 170), P(255, 170, 60));
  for (int i = 0; i < 4; i++) {
    int y = 58 + i * 36; p_rrect(30, y, SW - 60, 30, 9, P(30, 24, 74), P(30, 24, 74), 230);
    p_bubble(50, y + 15, (i * 2) % 6, false); text(N4[i], 70, y + 8, FM, WHITE, LAV);
    itoa_(BEST[i], b); text(b, SW - 40 - text_w(b, FM), y + 8, FM, GOLD, P(255, 170, 60));
  }
  textc("EFFACES A LA FERMETURE", SW / 2, 214, FS, P(150, 140, 205), P(150, 140, 205));
}

/* ---- zones sales ---- */
typedef struct { int16_t x, y, w, h; } rc_t;
#define MAXR (MAXANIM * 2 + 8)
static rc_t prev_r[MAXR], cur_r[MAXR]; static int prev_n, cur_n;
static uint16_t dmask; static int dx0[NSTRIP], dx1[NSTRIP];
static int force = 1, last_static = -1, mode;
static const game_t *A0; static int A1; static const char *S0, *S1; static const char **IT; static int N, SEL, BIG;
static uint32_t p_ver; static int p_angle, p_recoil, p_cur, p_next, p_lives, p_score, p_level, p_mult, p_fly, p_busy, p_shake, p_over, p_won;

static void mark(int x, int y, int w, int h) {
  if (w <= 0 || h <= 0) return;
  int xa = clampi(x, 0, SW), xb = clampi(x + w, 0, SW), a = clampi(y, 0, SCR_H - 1) / SHT, b = clampi(y + h - 1, 0, SCR_H - 1) / SHT;
  if (xb <= xa || y + h <= 0 || y >= SCR_H) return;
  for (int i = a; i <= b; i++) { if (!(dmask & (1 << i))) { dx0[i] = xa; dx1[i] = xb; dmask |= (uint16_t)(1 << i); } else { if (xa < dx0[i]) dx0[i] = xa; if (xb > dx1[i]) dx1[i] = xb; } }
}
static void mark_all(void) { dmask = (1 << NSTRIP) - 1; for (int i = 0; i < NSTRIP; i++) { dx0[i] = 0; dx1[i] = SW; } }
static void addr(int x, int y, int w, int h) { mark(x, y, w, h); if (cur_n < MAXR) cur_r[cur_n++] = (rc_t){(int16_t)x, (int16_t)y, (int16_t)w, (int16_t)h}; }

static void push_all(void) {
  for (int i = 0; i < NSTRIP; i++) {
    if (!((dmask >> i) & 1)) continue;
    sy = i * SHT; cx0 = dx0[i]; cx1 = dx1[i]; stride = cx1 - cx0; if (stride <= 0) continue;
    switch (mode) {
      case 0: scene_game(A0); break;
      case 1: scene_menu(S0, S1, IT, N, SEL, BIG, A1); break;
      case 2: scene_help(); break;
      default: scene_records(); break;
    }
    eadk_display_push_rect((eadk_rect_t){(uint16_t)cx0, (uint16_t)sy, (uint16_t)stride, SHT}, sb);
  }
}
void render_force_full(void) { force = 1; }

void render_game(const game_t *g, int tick) {
  (void)tick;
  int busy = game_busy(g), vis = !g->flying && !g->over && !g->won && !busy;
  int full = force || g->ver != p_ver || g->shake || p_shake || g->over != p_over || g->won != p_won;
  dmask = 0; cur_n = 0;
  if (g->flying) addr((g->fx >> 8) - BR - 2, (g->fy >> 8) - BR - 2, D + 6, D + 8);
  for (int i = 0; i < MAXANIM; i++) {
    if (g->fall[i].active) addr(g->fall[i].x - 13, g->fall[i].y - 13, 27, 29);
    if (g->pop[i].t) addr(g->pop[i].x - 50, g->pop[i].y - 50, 100, 124);
  }
  if (g->spark_t) addr(g->spark_x - 10, g->spark_y - 10, 20, 20);
  if (g->imp_t) addr(g->imp_x - 34, g->imp_y - 34, 68, 68);
  if (g->bonus_t) addr(g->bonus_x - 50, g->bonus_y - 14, 100, 36);
  for (int i = 0; i < prev_n; i++) mark(prev_r[i].x, prev_r[i].y, prev_r[i].w, prev_r[i].h);
  if (full) mark_all();
  else {
    if (g->angle != p_angle || g->recoil != p_recoil || g->cur != p_cur || g->flying != p_fly || busy != p_busy) mark(PIVOT_X - 50, PIVOT_Y - 50, 100, 80);
    if (g->next != p_next) mark(0, FY, FX, 70);
    if (g->lives != p_lives) mark(FX + FW, FY, SW - FX - FW, SCR_H - FY);
    if (g->score != p_score || g->level != p_level || g->mult != p_mult) mark(0, 0, SW, FY);
  }
  if (full || g->angle != p_angle || vis != pv_vis || g->cur != p_cur) {
    if (!full && pv_vis) { for (int i = 0; i < pvn; i++) mark(pv[i][0] - 4, pv[i][1] - 4, 8, 8); if (pv_tx >= 0) mark(pv_tx - 14, pv_ty - 14, 28, 28); }
    pv_vis = vis; pvn = vis ? game_preview(g, pv, 40, &pv_tx, &pv_ty) : 0; if (!vis) pv_tx = -1;
    if (!full) { for (int i = 0; i < pvn; i++) mark(pv[i][0] - 4, pv[i][1] - 4, 8, 8); if (pv_tx >= 0) mark(pv_tx - 14, pv_ty - 14, 28, 28); }
  }
  A0 = g; mode = 0; force = 0; last_static = -1;
  push_all();
  memcpy(prev_r, cur_r, sizeof(rc_t) * (size_t)cur_n); prev_n = cur_n;
  p_ver = g->ver; p_angle = g->angle; p_recoil = g->recoil; p_cur = g->cur; p_next = g->next; p_lives = g->lives; p_score = g->score;
  p_level = g->level; p_mult = g->mult; p_fly = g->flying; p_busy = busy; p_shake = g->shake; p_over = g->over; p_won = g->won;
}
void render_menu(const char *title, const char *sub, const char **items, int n, int sel, int big, int tick) { S0 = title; S1 = sub; IT = items; N = n; SEL = sel; BIG = big; A1 = tick; mode = 1; mark_all(); force = 1; last_static = -1; push_all(); }
void render_help(int page) { if (last_static == 20 + page) return; help_page = page; mode = 2; mark_all(); force = 1; push_all(); last_static = 20 + page; }
void render_records(const int *best, int tick) { (void)tick; if (last_static == 3) return; BEST = best; mode = 3; mark_all(); force = 1; push_all(); last_static = 3; }
