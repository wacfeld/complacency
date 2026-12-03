#include "asset.h"
#include "chart.h"
#include "log.h"
#include "config.h"
#include "util.h"

// encapsulate the font loading process since we have to do it 4 times
struct font {
    char *path;
    int size;
    TTF_Font **font;
};

bool load_assets(asset_t *assets, layout_t *layout, layout_t *layout_small, MIX_Mixer *mix, char *font_path, char *overlay_font_path, char *intro_audio_path, char *intro_chart_path) {
    memset(assets, 0, sizeof(*assets));

    bool success = true;

    struct font fonts[] = {
        {.path=font_path,         .size=layout->fontsize,               .font=&assets->font},
        {.path=font_path,         .size=layout_small->fontsize,         .font=&assets->font_small},
        {.path=overlay_font_path, .size=layout->overlay_fontsize,       .font=&assets->overlay_font},
        {.path=overlay_font_path, .size=layout_small->overlay_fontsize, .font=&assets->overlay_font_small},
    };
    const static int num_fonts = sizeof(fonts) / sizeof(*fonts);

    for(int i = 0; i < num_fonts; i++) {
        TTF_Font *font = TTF_OpenFont(fonts[i].path, fonts[i].size);

        if(font == NULL) {
            log_msg("Could not load font %s with size %d! SDL_ttf Error: %s\n", fonts[i].path, fonts[i].size, SDL_GetError());
            success = false;
        }

        else {
            *fonts[i].font = font;
        }

    }

    // load music
    MIX_Audio *intro = MIX_LoadAudio(mix, intro_audio_path, true);
    if(intro == NULL) {
        log_msg("Unable to load audio file %s! SDL_mixer error: %s\n", intro_audio_path, SDL_GetError());
        success = false;
    } else {
        assets->intro_audio = intro;
    }

    // intro chart must not fail to load
    if(parse_chart(&assets->intro_chart, intro_chart_path) == false) {
        log_msg("Unable to load chart %s!\n", intro_chart_path);
        success = false;
    }
    assets->intro_chart.loop = true;

    return success;
}

void unload_assets(asset_t *assets) {
    TTF_CloseFont(assets->font);
    assets->font = NULL;

    TTF_CloseFont(assets->font_small);
    assets->font_small = NULL;

    TTF_CloseFont(assets->overlay_font);
    assets->overlay_font = NULL;

    TTF_CloseFont(assets->overlay_font_small);
    assets->overlay_font_small = NULL;

    MIX_DestroyAudio(assets->song_audio);
    assets->song_audio = NULL;
    MIX_DestroyAudio(assets->intro_audio);
    assets->intro_audio = NULL;

    cleanup_chart(&assets->intro_chart);
    cleanup_chart(&assets->song_chart);
}

// load the audio and chart for a song
bool load_song(asset_t *assets, chart_dir *cd, int chart_ind, MIX_Mixer *mix) {
    // only reload the audio if it has changed, to avoid long load times on restart
    if(!streq(assets->song_audio_path, cd->audio)) {
        // unload previous
        MIX_DestroyAudio(assets->song_audio);
        assets->song_audio = NULL;
        
        // load audio
        MIX_Audio *audio = MIX_LoadAudio(mix, cd->audio, true);
        if(audio == NULL) {
            log_msg("Unable to load audio file %s! SDL_Mixer error: %s\n", cd->audio, SDL_GetError());
            return false;
        }
        assets->song_audio = audio;
        strcpy(assets->song_audio_path, cd->audio);
    }

    // unload previous chart
    cleanup_chart(&assets->song_chart);
    assets->song_chart.lines = NULL;

    // set chart path and load chart
    strcpy(assets->song_chart_path, cd->charts[chart_ind]);
    bool success = parse_chart(&assets->song_chart, assets->song_chart_path);
    if(!success) {
        log_msg("Unable to load chart %s!\n", assets->song_chart_path);
        MIX_DestroyAudio(assets->song_audio);

        assets->song_audio = NULL;
        assets->song_audio_path[0] = '\0';

        reset_chart(&assets->song_chart);

        return false;
    }
    assets->song_chart.loop = false;

    return true;
}

