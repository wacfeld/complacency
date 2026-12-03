#ifndef ASSET_H
#define ASSET_H

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "SDL3_mixer/SDL_mixer.h"

#include "chart.h"
#include "layout.h"
#include "chartdir.h"

typedef struct layout layout_t;

typedef struct asset {
    TTF_Font *font;
    TTF_Font *font_small;
    TTF_Font *overlay_font;
    TTF_Font *overlay_font_small;

    MIX_Audio *intro_audio;
    chart_t intro_chart;

    MIX_Audio *song_audio;
    chart_t song_chart;
    char song_chart_path[1024];
    char song_audio_path[1024];
} asset_t;

bool load_assets(asset_t *assets, layout_t *layout, layout_t *layout_small, MIX_Mixer *mix, char *font_path, char *overlay_font_path, char *intro_audio_path, char *intro_chart_path);
void unload_assets(asset_t *assets);

bool load_song(asset_t *assets, chart_dir *cd, int chart_ind, MIX_Mixer *mix);

#endif
