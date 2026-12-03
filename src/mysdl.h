#ifndef MYSDL_H
#define MYSDL_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "SDL3_mixer/SDL_mixer.h"

#include "layout.h"
#include "asset.h"
#include "render.h"

typedef struct asset asset_t;
typedef struct layout layout_t;

typedef struct sdl {
    screen_t screen;
    MIX_Mixer *mix;
    MIX_Track *track;
} sdl_t;

bool init_sdl(sdl_t *sdl, asset_t *assets, layout_t *layout, layout_t *layout_small);
void cleanup_sdl(sdl_t *sdl, asset_t *assets, layout_t *layout, layout_t *layout_small);

#endif
