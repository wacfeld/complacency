#include "input.h"
#include "keybinds.h"
#include "game.h"
#include "eval.h"
#include "log.h"
#include "util.h"
#include "results.h"

#include <stdlib.h>
#include <stdio.h>

void update_lanes(game_t *game) {
    for(int i = 0; i < MAX_KEYS; i++) {
       bool active = game->keyboard_state[i] || game->controller_state[i];

       if(active) {
            if(game->lanes[i] == OFF) {
                game->lanes[i] = PRESS;
            }
            else {
                game->lanes[i] = PRESS_HOLD;
            }
       }
       else {
            game->lanes[i] = OFF;
       }
    }
}

void handle_config(game_t *game, uint32_t flags) {
    bool shift = game->keyboard_state[SHIFT_KEY] || game->controller_state[SHIFT_KEY];

    if((flags & MASK(UP_KEY)) || (flags & MASK(DOWN_KEY))) {
        if(flags & MASK(UP_KEY)) {
            game->conf_ind = shift ? 0 : game->conf_ind - 1;
        }
        if(flags & MASK(DOWN_KEY)) {
            game->conf_ind = shift ? NUM_CONFIG - 1 : game->conf_ind + 1;
        }

        if(game->conf_ind < 0) game->conf_ind = 0;
        if(game->conf_ind >= NUM_CONFIG) game->conf_ind = NUM_CONFIG-1;
    }
    
    if((flags & MASK(RIGHT_KEY)) || (flags & MASK(LEFT_KEY))) {
        int ind = game->conf_ind;
        conf_t *conf = &game->config[ind];
        int amt;

        if(conf->type == TIME || conf->type == NUMBER) {
            amt = shift ? conf->shift_amt : conf->amt;
        }
        else {
            amt = 1;
        }

        if(flags & MASK(RIGHT_KEY)) {
            conf->val += amt;
        }
        if(flags & MASK(LEFT_KEY)) {
            conf->val -= amt;
        }

        if(conf->type == TIME || conf->type == NUMBER) {
            if(conf->val < conf->min) conf->val = conf->min;
            if(conf->val > conf->max) conf->val = conf->max;
        }
        else {
            if(conf->val < 0) conf->val = 0;
            if(conf->val >= conf->num_options) conf->val = conf->num_options - 1;
        }
    }
}

void poll_report(game_t *game) {
    SDL_Event e;
    SDL_zero(e);

    while(SDL_PollEvent(&e) == true) {
        uint32_t flags = preprocess_event(game, &e);
        if(flags & QUIT_MASK) {
            game->state = QUIT;
            return;
        }

        if(flags & MASK(MENU)) {
            setup_intro(game);
            return;
        }

        if(flags & MASK(RESTART)) {
            setup_play(game, false);
            return;
        }

        if(flags & MASK(START)) {
            if(game->results_path[0] != '\0') {
                launch_img_viewer(game->results_path);
            }
            return;
        }
    }
}

void handle_surprise(game_t *game) {
    //const int surprise_interval = 150; // ms
    static int last_update = -1;

    conf_t *surp = &game->config[CONF_SURPRISE];
    int amt = surp->val;

    if(amt > 0) {
        int interval = 1000 / (1 << (amt-1));
        Uint64 real_time = SDL_GetTicks();
        if(real_time - last_update < interval) {
            return;
        }
        else {
            last_update = real_time;
        }

        // reload the chart
        cleanup_chart(&game->assets->song_chart);
        int success = parse_chart(&game->assets->song_chart, game->assets->song_chart_path);
        if(!success) {
            char str[1100];
            sprintf(str, "Error loading chart %s! See logfile", game->assets->song_chart_path);
            set_error_status(game, str);
            return;
        } else {
            const char *start_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[START]));
            const char *restart_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[RESTART]));
            const char *menu_name = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[MENU]));
            sprintf(game->status_str, "PAUSED - %s = restart, %s = menu\npress %s to resume", restart_name, menu_name, start_name);
            game->status_clr = game->layout->text_clr;
            game->status_repeat = 0;
        }

        game->chart = &game->assets->song_chart;
        reset_chart(game->chart);

        update_chart(game);

        seek_chart(game->chart, game->chart->cur_time);
    }
}

void poll_pause(game_t *game) {
    SDL_Event e;
    SDL_zero(e);

    while(SDL_PollEvent(&e) == true) {
        uint32_t flags = preprocess_event(game, &e);
        if(flags & QUIT_MASK) {
            game->state = QUIT;
            return;
        }

        if(flags & MASK(START)) {
            setup_play(game, true);
            return;
        }
        else if(flags & MASK(RESTART)) {
            setup_play(game, false);
            return;
        }
        else if(flags & MASK(MENU)) {
            setup_intro(game);
            return;
        }
    }

    handle_surprise(game);
}

void poll_play(game_t *game) {
    SDL_Event e;
    SDL_zero(e);

    while(SDL_PollEvent(&e) == true) {
        uint32_t flags = preprocess_event(game, &e);
        if(flags & QUIT_MASK) {
            game->state = QUIT;
            return;
        }

        if(flags & MASK(START)) {
            setup_pause(game);
            return;
        }
    }

    // if audio over, end gameplay
    if(!MIX_TrackPlaying(game->sdl->track)) {
        setup_report(game);
        return;
    }

    // if chart says to end, end gameplay
    if(game->chart->end_time != -1 && game->chart->end_time < game->chart->cur_time) {
        setup_report(game);
        return;
    }

    // display the time, score, and max combo on the status line
    //int tm = game->chart->cur_time * 60 / game->chart->bpm / 1000;
    Sint64 samp = MIX_GetTrackPlaybackPosition(game->sdl->track);
    Sint64 seconds = MIX_TrackFramesToMS(game->sdl->track, samp) / 1000;
    int min = seconds / 60;
    int sec = seconds % 60;

    double avg_rank = get_avg_rank(game->chart->rank_counts);
    char whole[10], frac[10];
    score_str(avg_rank, whole, frac);

    const char *s = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[START]));

    sprintf(game->status_str, "MAX COMBO %4d    %2d:%02d    SCORE %s.%s\npress %s to pause", game->chart->max_combo, min, sec, whole, frac, s);
    game->status_clr = game->layout->text_clr;
    game->status_repeat = 0;
}

void poll_intro(game_t *game) {
    SDL_Event e;
    SDL_zero(e);

    while(SDL_PollEvent(&e) == true) {
        uint32_t flags = preprocess_event(game, &e);
        if(flags & QUIT_MASK) {
            game->state = QUIT;
            return;
        }

        handle_config(game, flags);

        if(flags & MASK(START)) {
            setup_play(game, false);
            return;
        }
        else if(flags & MASK(RESTART)) {
            // reload chart directory
            init_chartdir(game);

            MIX_DestroyAudio(game->assets->song_audio);
            game->assets->song_audio = NULL;
            game->assets->song_audio_path[0] = '\0';
        }
    }

    // if selected song has changed, update song index and chart list
    conf_t *songs = &game->config[CONF_SONG];
    conf_t *charts = &game->config[CONF_CHART];

    if(songs->num_options == 0 || charts->num_options == 0) {
        game->song_ind = -1;
        game->chart_ind = -1;
        songs->info[songs->val][0] = '\0';
    }

    else {
        int ind = songs->val;
        if(game->song_ind != ind) {
            game->song_ind = ind;

            strcpy(songs->info[ind], game->chartdirs[ind].info);
            populate_chartlist(&game->chartdirs[ind], charts);

            // reset seek
            // conf_t *seek = &game->config[CONF_SEEK];
            // seek->val = 0;
        }

        // update chart index
        game->chart_ind = charts->val;
    }
}

void poll_inputs(game_t *game) {
    if(game->state == INTRO) {
        poll_intro(game);
    } else if(game->state == PLAY) {
        poll_play(game);
    } else if(game->state == PAUSE) {
        poll_pause(game);
    } else if(game->state == REPORT) {
        poll_report(game);
    }
}
