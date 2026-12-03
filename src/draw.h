#ifndef DRAW_H
#define DRAW_H

#include "layout.h"
#include "render.h"
#include "chart.h"
#include "game.h"

void init_targets(layout_t *layout);
void draw_notes(screen_t *screen, layout_t *layout, chart_t *chart, int vis_latency);
void draw_keymap(screen_t *screen, layout_t *layout, game_t *game);
void draw_eval(screen_t *screen, layout_t *layout, int k, const note_t *note, const eval_t *eval);
void draw_targets(screen_t *screen, layout_t *layout, game_t *game, bool eval);
void draw_lines(screen_t *screen, layout_t *layout);
void draw_conf(screen_t *screen, layout_t *layout, game_t *game);
void draw_report(screen_t *screen, layout_t *layout, game_t *game);
void draw_status(screen_t *screen, layout_t *layout, SDL_Color clr, char *s, int repeat);
void draw_nowplaying(screen_t *screen, layout_t *layout, game_t *game);
void draw_overlay(screen_t *screen, layout_t *layout, game_t *game);
void draw_lanes(screen_t *screen, layout_t *layout);
void draw_keybinds(screen_t *screen, layout_t *layout, game_t *game);

#endif
