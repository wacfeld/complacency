#include <stdio.h>

#include "mysdl.h"
#include "log.h"
#include "version.h"

bool init_sdl(sdl_t *sdl, asset_t *assets, layout_t *layout, layout_t *layout_small) {
    char window_name[100];
    sprintf(window_name, "complacency %s", version_string);

    memset(sdl, 0, sizeof(*sdl));
    if(SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK) == false) {
        log_msg("SDL could not be initialized! SDL error: %s\n", SDL_GetError());
        return false;
    }

    if(SDL_CreateWindowAndRenderer(window_name, layout->screen_width, layout->screen_height, 0, &sdl->screen.win, &sdl->screen.rend) == false) {
        log_msg("Window could not be created! SDL error: %s\n", SDL_GetError());
        return false;
    }

    SDL_SetRenderDrawBlendMode(sdl->screen.rend, SDL_BLENDMODE_BLEND);

    /*
    if(SDL_SetRenderVSync(sdl->screen.rend, 1) == false) {
        log_msg("Could not enable VSync! SDL error: %s\n", SDL_GetError());
        return false;
    }
    */

    if(TTF_Init() == false) {
        log_msg("SDL_ttf could not be initialized! SDL_ttf error: %s\n", SDL_GetError());
        return false;
    }

    if(MIX_Init() == false) {
        log_msg("SDL_mixer could not be initialized! SDL_mixer error: %s\n", SDL_GetError());
        return false;
    }

    sdl->mix = MIX_CreateMixerDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, NULL);
    if(sdl->mix == NULL) {
        log_msg("SDL_mixer could not create mixer! SDL_mixer error: %s\n", SDL_GetError());
        return false;
    }

    sdl->track = MIX_CreateTrack(sdl->mix);
    if(sdl->track == NULL) {
        log_msg("Failed to create audio track! SDL_mixer error: %s\n", SDL_GetError());
        return false;
    }

    char font_path[] = "assets/CourierPrime/CourierPrime-Regular.ttf";
    char overlay_font_path[] = "assets/Inter/Inter_28pt-ExtraBold.ttf";
    char intro_audio_path[] = "assets/Rhythm/rhythm.wav";
    char intro_chart_path[] = "assets/Rhythm/1-Normal.txt";
    if(load_assets(assets, layout, layout_small, sdl->mix, font_path, overlay_font_path, intro_audio_path, intro_chart_path) == false) {
        log_msg("Could not load assets!\n");
        return false;
    }

    assets->song_audio = NULL;
    assets->song_chart.lines = NULL;
    assets->song_chart_path[0] = '\0';
    assets->song_audio_path[0] = '\0';

    init_layout(layout, assets->font, assets->overlay_font);
    init_layout(layout_small, assets->font_small, assets->overlay_font_small);

    return true;
}

void cleanup_sdl(sdl_t *sdl, asset_t *assets, layout_t *layout, layout_t *layout_small) {
    cleanup_layout(layout);
    cleanup_layout(layout_small);

    MIX_DestroyTrack(sdl->track);
    sdl->track = NULL;

    MIX_DestroyMixer(sdl->mix);
    sdl->mix = NULL;

    SDL_DestroyRenderer(sdl->screen.rend);
    sdl->screen.rend = NULL;

    SDL_DestroyWindow(sdl->screen.win);
    sdl->screen.win = NULL;

    unload_assets(assets);

    MIX_Quit();
    TTF_Quit();
    SDL_Quit();
}
