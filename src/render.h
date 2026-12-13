#ifndef RENDER_H
#define RENDER_H
#include "game.h"
#include "eadk.h"
void render_init(void);
void render_force_full(void);   /* (tests) force un redessin complet */
void render_game(const game_t *g, int tick);
void render_menu(const char *title, const char *sub, const char **items, int n, int sel, int big, int tick);
void render_help(int page);                /* page 0..2 */
void render_records(const int *best, int tick);
#endif
