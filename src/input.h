#ifndef INPUT_H
#define INPUT_H

#include <SDL3/SDL.h>
#include "game.h"

void update_lanes(game_t *game);
void handle_config(game_t *game, uint32_t flags);
void poll_inputs(game_t *game);

#endif
