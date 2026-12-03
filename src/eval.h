#ifndef EVAL_H
#define EVAL_H

#include <SDL3/SDL.h>

#include "chart.h"
#include "game.h"

extern const int capture_window;
extern const SDL_Color eval_clr[];
extern const char eval_letter[];
extern const SDL_Color pending_clr;
#define TIMING_MAX 175 // should be equal to capture window. too lazy to merge them

int rank_timing(int ms);
void evaluate(game_t *game);
double get_avg_rank(int *rank_counts);
int get_latest_eval_ind(game_t *game, int k);
void score_str(double avg_rank, char *whole_str, char *frac_str);

#endif
