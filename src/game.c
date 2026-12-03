#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#include <SDL3/SDL.h>
#include "SDL3_mixer/SDL_mixer.h"

#include "util.h"
#include "game.h"
#include "input.h"
#include "keybinds.h"
#include "eval.h"
#include "results.h"
#include "log.h"

bool init_game(game_t *game, sdl_t *sdl, asset_t *assets, layout_t *layout, layout_t *layout_small) {
    // init fields
    game->sdl = sdl;
    game->assets = assets;
    game->layout = layout;

    // init SDL stuff and load assets
    if(init_sdl(sdl, assets, layout, layout_small) == false) {
        log_msg("Unable to initialize program!\n");
        return false;
    }

    // load keybinds from file
    read_keybinds("config/keybinds.txt");

    read_turntable_sensitivity("config/turntable.txt");

    // load chart directories
    init_chartdir(game);

    load_conf("config/settings.txt", game->config, NUM_CONFIG);

    setup_intro(game);

    // clear lane/keybinding state variables
    for(int i = 0; i < NUM_KEYBINDS; i++) {
        game->keyboard_state[i] = false;
        game->controller_state[i] = false;
    }
    for(int i = 0; i < MAX_KEYS; i++) {
        game->lanes[i] = OFF;
    }
    game->axis = 0;

    game->results_path[0] = '\0';

    return true;
}

void setup_intro(game_t *game) {
    game->chart = &game->assets->intro_chart;
    reset_chart(game->chart);

    MIX_SetTrackAudio(game->sdl->track, game->assets->intro_audio);
    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetNumberProperty(props, MIX_PROP_PLAY_LOOPS_NUMBER, -1);
    MIX_PlayTrack(game->sdl->track, props);
    SDL_DestroyProperties(props);

    const char *s1 = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[SHIFT_KEY]));
    const char *s2 = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[START]));
    sprintf(game->status_str, "hold %s to adjust settings faster\npress %s to start", s1, s2);

    game->status_clr = game->layout->text_clr;
    game->status_repeat = 0;

    game->nowplaying[0] = '\0';

    game->state = INTRO;
}

// verify that seek value does not go past end of song; display error and return false otherwise
bool validate_seek(game_t *game, int seconds) {
    int frames = MIX_TrackMSToFrames(game->sdl->track, seconds * 1000);
    int audio_frames = MIX_GetAudioDuration(game->assets->song_audio);

    if(frames + 10000 > audio_frames) {
        int audio_seconds = MIX_TrackFramesToMS(game->sdl->track, audio_frames) / 1000;
        int a = seconds / 60, b = seconds % 60;
        int c = audio_seconds / 60, d = audio_seconds % 60;

        char str[200];
        sprintf(str, "Invalid seek (song is %d:%02d, seek is %d:%02d)", c, d, a, b);
        set_error_status(game, str);

        return false;
    }

    return true;
}

void setup_play(game_t *game, bool resume) {
    if(!resume) {
        if(game->song_ind == -1) {
            char str[1024];
            const char *restart_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[RESTART]));
            sprintf(str, "No song selected! Reload chart directory with %s", restart_name);
            set_error_status(game, str);
            return;
        }

        // load or reload
        bool success = load_song(game->assets, &game->chartdirs[game->song_ind], game->chart_ind, game->sdl->mix);
        if(!success) {
            char str[1100];
            sprintf(str, "Error loading chart %s!\nSee console/logfile", game->assets->song_chart_path);
            set_error_status(game, str);
            return;
        }

        conf_t *sk = &game->config[CONF_SEEK];
        if(!validate_seek(game, sk->val)) {
            return;
        }

        game->chart = &game->assets->song_chart;
        reset_chart(game->chart);

        sprintf(game->nowplaying, "%s - %s", game->chart->song, game->chart->difficulty);

        MIX_SetTrackAudio(game->sdl->track, game->assets->song_audio);

        seek(game->sdl->track, game->chart, sk->val);
    }

    else {
        // if chart previously failed to load, try again
        if(game->chart->lines == NULL) {
            bool success = parse_chart(&game->assets->song_chart, game->assets->song_chart_path);
            if(!success) {
                char str[1100];
                sprintf(str, "Error loading chart %s!\nSee console/logfile", game->assets->song_chart_path);
                set_error_status(game, str);
                reset_chart(game->chart);
                return;
            }
        }
        MIX_ResumeTrack(game->sdl->track);
    }

    game->state = PLAY;
}

void setup_pause(game_t *game) {
    MIX_PauseTrack(game->sdl->track);

    const char *start_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[START]));
    const char *restart_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[RESTART]));
    const char *menu_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[MENU]));
    sprintf(game->status_str, "PAUSED - %s = restart, %s = menu\npress %s to resume", restart_name, menu_name, start_name);
    game->status_clr = game->layout->text_clr;
    game->status_repeat = 0;

    game->state = PAUSE;
}

void setup_report(game_t *game) {
    // make sure track is stopped
    if(MIX_TrackPlaying(game->sdl->track)) {
        MIX_StopTrack(game->sdl->track, 0);
    }

    game->state = REPORT;

    const char *s1 = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[START]));
    const char *s2 = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[RESTART]));
    const char *s3 = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[MENU]));
    sprintf(game->status_str, "press %s to view results\n%s = restart, %s = menu", s1, s2, s3);
    game->status_clr = game->layout->text_clr;
    game->status_repeat = 0;

    // write results
    write_results(game, game->chart, "results");
}

// seek chart to time in subdivisions
void seek_chart(chart_t *chart, int target) {
    while(chart->eval_ind < chart->len && chart->lines[chart->eval_ind].time < target) {
        // mark notes as skipped so the drawer knows to ignore them
        for(int k = 0; k < chart->numkeys; k++) {
            if(chart->lines[chart->eval_ind].notes[k].type != NONE) {
                chart->lines[chart->eval_ind].eval[k].state = SKIPPED;
            }
        }

        chart->eval_ind++;
    }
}

// seek the song and chart to the desired position and start playback
// does not work on looped charts. sorry
void seek(MIX_Track *track, chart_t *chart, int seconds) {
    int frames = MIX_TrackMSToFrames(track, seconds * 1000);
    chart->eval_ind = 0;

    // set chart ind for eval
    int target = seconds * 1000 * chart->bpm / 60;
    seek_chart(chart, target);

    SDL_PropertiesID props = SDL_CreateProperties();
    SDL_SetNumberProperty(props, MIX_PROP_PLAY_START_FRAME_NUMBER, frames);
    MIX_PlayTrack(track, props);
    SDL_DestroyProperties(props);
}

void update_chart(game_t *game) {
    Sint64 samp = MIX_GetTrackPlaybackPosition(game->sdl->track);
    Sint64 ms = MIX_TrackFramesToMS(game->sdl->track, samp);
    //printf("samp is %lld, ms is %lld\n", samp, ms);

    int new_time = game->chart->bpm * ms / 60;

    /*
    if(new_time >= game->chart->total_time) {
        new_time = game->chart->total_time;
    }
    */

    // loop
    if(new_time < game->chart->cur_time && game->chart->loop) {
        reset_chart(game->chart);
    }

    game->chart->cur_time = new_time;
}

void set_status_h(game_t *game, char *s, SDL_Color clr, bool count) {
    if(count && strcmp(game->status_str, s) == 0) {
        game->status_repeat++;
    } else {
        game->status_repeat = 0;
        strcpy(game->status_str, s);
    }
    game->status_clr = clr;
}

void set_error_status(game_t *game, char *s) {
    SDL_Color red = {.r=255, .g=0, .b=0, .a=255};
    set_status_h(game, s, red, true);
}

void set_message_status(game_t *game, char *s) {
    set_status_h(game, s, game->layout->text_clr, true);
}

void init_chartdir(game_t *game) {
    game->num_chartdirs = get_all_charts("charts", game->chartdirs, MAX_CHARTDIRS);
    if(game->num_chartdirs <= 0) {
        SDL_Log("Failed to load charts!\n");

        const char *restart_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[RESTART]));
        char str[1024];
        sprintf(str, "Error loading charts! Fix error then press %s to try again", restart_name);
        set_error_status(game, str);

        conf_t *songs = &game->config[CONF_SONG];
        conf_t *charts = &game->config[CONF_CHART];
        songs->num_options = 0;
        charts->num_options = 0;
    }

    else {
        // put all song names into config menu
        conf_t *songs = &game->config[CONF_SONG];
        populate_songlist(game->chartdirs, game->num_chartdirs, songs);

        // put all charts for first song into config menu
        conf_t *charts = &game->config[CONF_CHART];
        populate_chartlist(&game->chartdirs[0], charts);
        strcpy(songs->info[0], game->chartdirs[0].info);

        set_message_status(game, "Reloaded chart directory!");
        /*
        sprintf(game->status_str, "press %s to start", SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[START])));
        game->status_clr = game->layout->text_clr;
        game->status_repeat = 0;
        */
    }
}
