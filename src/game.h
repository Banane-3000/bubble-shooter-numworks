#ifndef GAME_H
#define GAME_H
#include <stdint.h>
#include <stdbool.h>

/* Geometrie (ecran 320x240) */
#define COLS 12
#define ROWS 13
#define LOSE_ROW 11
#define D 20            /* diametre bulle */
#define BR 10           /* rayon */
#define RH 17           /* hauteur de rangee */
#define FX 40           /* x du terrain */
#define FY 20           /* y du terrain */
#define FW (COLS * D)   /* largeur terrain = 240 */
#define PIVOT_X (FX + FW / 2)
#define PIVOT_Y 218
#define NCOL 6          /* couleurs jouables ; indice 6 = argent (UI) */
#define MAXANIM 160
#define ANGLES 101

typedef struct { int16_t x, y, vy; int8_t vx, color; bool active; } fall_t;
typedef struct { int16_t x, y; int8_t color, t; } pop_t;

typedef struct {
  int8_t g[ROWS][COLS];   /* -1 = vide, sinon couleur */
  int par;                /* decalage de parite des rangees */
  int difficulty, level, ncolors, maxlives, lives, score, popped_total;
  int cur, next, angle;
  bool flying; int fx, fy, fvx, fvy; /* virgule fixe 8.8 */
  bool shot_pending, pending_row, over, won;
  fall_t fall[MAXANIM];
  pop_t pop[MAXANIM];
  int spark_x, spark_y, spark_t;
  int bonus, bonus_x, bonus_y, bonus_t;
  int recoil, shake, combo, mult;
  int imp_x, imp_y, imp_t;
  uint32_t ver;           /* change des que la grille change (pour le rendu partiel) */
} game_t;

void game_seed(uint32_t s);
void game_start(game_t *g, int difficulty, int level, int keep_score);
int  game_cols(const game_t *g, int r);
void game_cell_xy(const game_t *g, int r, int c, int *x, int *y);
bool game_fire(game_t *g);
void game_update(game_t *g, int steps); /* steps = sous-pas de 2 px pour la bulle en vol */
bool game_busy(const game_t *g);
void game_finish_shot(game_t *g);
int  game_preview(const game_t *g, int16_t pts[][2], int max, int *tx, int *ty); /* tx=-1 : pas de cible */ /* trajectoire pointillee */
#endif
