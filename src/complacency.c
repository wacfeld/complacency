#include <stdlib.h>
#include <time.h>
#include <stdio.h>

#include <SDL3/SDL.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include "SDL3_mixer/SDL_mixer.h"

#include "version.h"
#include "chartdir.h"
#include "render.h"
#include "layout.h"
#include "chart.h"
#include "game.h"
#include "eval.h"
#include "mysdl.h"
#include "input.h"
#include "draw.h"
#include "config.h"
#include "log.h"

// at the end of main() this should be set to true to indicate everything is normal
// otherwise cleanup() will keep the terminal open to display any logged error messages
bool exited_normally = false;

game_t game = {
    .config = {
        // placeholders to be populated later
        [CONF_SONG] = {.type=LIST, .name="SONG"},
        [CONF_CHART] = {.type=LIST, .name="CHART"},

        [CONF_SEEK] = {
            .type=TIME, .name="SEEK", .min=0, .max=1000000, .amt=1, .shift_amt=10, .val=0,
            .info={"when to start from"}
        },
        [CONF_LATENCY] = {
            .type=NUMBER, .name="OFFSET", .min=-500, .max=500, .amt=1, .shift_amt=10, .val=0,
            .info={"input offset (ms)\nincrease if late\ndecrease if early"}
        },
        [CONF_VISUAL_LATENCY] = {
            .type=NUMBER, .name="V.OFFSET", .min=-500, .max=500, .amt=1, .shift_amt=10, .val=0,
            .info={"visual offset (ms)\nincrease if notes appear late"}
        },
        [CONF_SPEED] = {
            .type=NUMBER, .name="SPEED", .min=100, .max=3000, .amt=10, .shift_amt=100, .val=600,
            .info={"note fall speed (px/s)"}
        },
        [CONF_COLORS] = {
            .type=LIST, .name="COLORS", .options={"SET BY CHART", "CUSTOM", "HYBRID", "OFF"}, .num_options=4, .val=0,
            .info={"let chart set note colors", "set colors with config/colors.txt", "note heads custom\nnote bodies set by chart", "no note colors"}
        },
        [CONF_JUDGMENT] = {
            .type=LIST, .name="JUDGMENT", .options={"DEFAULT", "PER LANE", "HIDE"}, .num_options=3, .val=0,
            .info={"show last judgment", "show last judgment for each lane", "no judgment overlay"}
        },
        [CONF_COMBO] = {
            .type=LIST, .name="COMBO", .options={"SHOW", "HIDE"}, .num_options=2, .val=0,
            .info={"show current combo", "no combo overlay"}
        },
        [CONF_SURPRISE] = {
            .type=NUMBER, .name="SURPRISE", .min=0, .max=11, .amt=1, .shift_amt=1, .val=0,
            .info={"it's a surprise"}
        }
    },
    .conf_ind = 0,
    .song_ind = 0,
    .chart_ind = 0,
    .status_str = ""
};

sdl_t sdl;
asset_t assets;

static const SDL_Color even_clr = {.r=255, .g=255, .b=255, .a=255};
static const SDL_Color odd_clr = {.r=0, .g=191, .b=255, .a=255};

// layout targeting smaller displays (lower bound 768px tall)
layout_t layout_small = {
    .screen_width = 560,
    .screen_height = 700,

    .fontsize = 14,
    .overlay_fontsize = 49,

    .overlay_alpha = 96,
    .overlay_ypercent = 35,

    .numkeys = 7,

    .middle_width = 67,
    .side_width = 49,
    .note_height = 14,
    .target_ypercent = 73,
    .spacing = 7,

    .tri_height = 12,
    .tri_gap=5,
    .margin = 7,

    .slider_ypercent = 78,
    .slider_thickness = 2,
    .slider_height = 7,
    .slider_bg = {.r=255, .g=255, .b=255, .a=80},

    .font = NULL,
    .overlay_font=NULL,

    // .targets = NULL,
    .target_clr = {.r=255, .g=255, .b=255, .a=80},
    .pressed_clr = {.r=255, .g=255, .b=255, .a=10},
    .text_clr = {.r=255, .g=255, .b=255, .a=255},

    .lane_alt_clr = {.r=255, .g=255, .b=255, .a=10},

    .custom_clrs = {even_clr, odd_clr, even_clr, odd_clr, even_clr, odd_clr, even_clr},

    .conf_ypercent = 87,
    // .conf_xpercent = 20,
    .conf_left_xpercent = 13,
    .conf_mid_xpercent = 18,
    .conf_right_xpercent = 85,
    .conf_preview = 2,
    .preview_offset = 14,

    .stat_ypercent = 97,
    .report_ypercent = 78,
    .nowplaying_ypercent = 94,

    .hybrid_outline_thickness = 7,

    .nowplaying_wrapwidth = 420,

    .keybinds_ypercent = 80
};

layout_t layout = {
    .screen_width = 800,
    .screen_height = 1000,

    .fontsize = 20,
    .overlay_fontsize = 70,

    .overlay_alpha = 96,
    .overlay_ypercent = 35,

    .numkeys = 7,

    .middle_width = 90,
    .side_width = 70,
    .note_height = 20,
    .target_ypercent = 73,
    .spacing = 10,

    .tri_height = 18,
    .tri_gap=8,
    .margin = 10,

    .slider_ypercent = 78,
    .slider_thickness = 3,
    .slider_height = 10,
    .slider_bg = {.r=255, .g=255, .b=255, .a=80},

    .font = NULL,
    .overlay_font=NULL,

    // .targets = NULL,
    .target_clr = {.r=255, .g=255, .b=255, .a=80},
    .pressed_clr = {.r=255, .g=255, .b=255, .a=10},
    .text_clr = {.r=255, .g=255, .b=255, .a=255},

    .lane_alt_clr = {.r=255, .g=255, .b=255, .a=10},

    .custom_clrs = {even_clr, odd_clr, even_clr, odd_clr, even_clr, odd_clr, even_clr},

    .conf_ypercent = 87,
    // .conf_xpercent = 20,
    .conf_left_xpercent = 13,
    .conf_mid_xpercent = 18,
    .conf_right_xpercent = 85,
    .conf_preview = 2,
    .preview_offset = 21,

    .stat_ypercent = 97,
    .report_ypercent = 78,
    .nowplaying_ypercent = 94,

    .hybrid_outline_thickness = 10,

    .nowplaying_wrapwidth = 600,

    .keybinds_ypercent = 80
};

layout_t *cur_layout = &layout;

void monitor_framerate() {
    static Uint64 old_time = 0;
    static int c = 0;
    if(old_time == 0) {
        old_time = SDL_GetTicks();
    }

    if(c++ == 100) {
        Uint64 new_time = SDL_GetTicks();
        log_msg("running at %llu fps\n", 100 * 1000 / (new_time - old_time));

        c = 0;
        old_time = new_time;
    }
}

void cleanup() {
    cleanup_sdl(&sdl, &assets, &layout, &layout_small);
    terminate_log();
    if(!exited_normally) {
        puts("press any key to continue");
        getchar();
    }
}

int main(int argc, char **argv) {
    int exit_code = 0;
    atexit(cleanup);

    bool success = init_log("log");
    if(!success) {
        exit_code = 1;
        return exit_code;
    }

    log_msg("complacency %s log start\n", version_string);
    srand(time(NULL));

    const int fps = 200;
    const Uint64 ns_per_frame = 1000*1000*1000 / fps;

    bool juststarted = true;

    success = init_game(&game, &sdl, &assets, &layout, &layout_small);
    if(!success) {
        exit_code = 1;
    }

    if(exit_code == 0) {
        while(game.state != QUIT) {
            // check display resolution and resize if necessary
            const SDL_DisplayMode *mode = get_display_mode(&sdl.screen);
            if(mode == NULL) {
                log_msg("could not get display mode! SDL Error %s\n", SDL_GetError());
            }
            else {
                layout_t *old_layout = cur_layout;
                if(mode->h < 1000) {
                    cur_layout = &layout_small;
                } else {
                    cur_layout = &layout;
                }
                if(old_layout != cur_layout) {
                    bool resized = SDL_SetWindowSize(sdl.screen.win, cur_layout->screen_width, cur_layout->screen_height);
                    if(!resized) {
                        log_msg("Could not resize window! SDL error %s\n", SDL_GetError());
                    }

                    // center the window on startup
                    if(juststarted) {
                        SDL_SetWindowPosition(sdl.screen.win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
                    }
                }

            }
            juststarted = false;

            Uint64 frame_start = SDL_GetTicksNS();
            //monitor_framerate();

            if(game.state == INTRO || game.state == PLAY) {
                update_chart(&game);
            }

            state_t old_state = game.state;
            poll_inputs(&game);
            update_lanes(&game);

            // if the state has changed, restart the loop
            if(game.state != old_state) {
                continue;
            }

            if(game.state == INTRO || game.state == PLAY) {
                evaluate(&game);
            }

            SDL_SetRenderDrawColor(sdl.screen.rend, 0x00, 0x00, 0x00, 0x00);
            SDL_RenderClear(sdl.screen.rend);

            conf_layout(cur_layout, game.config, NUM_CONFIG);

            conf_t *vis_lat_conf = &game.config[CONF_VISUAL_LATENCY];
            int vis_latency = vis_lat_conf->val;

            layout_background(&sdl.screen, cur_layout, &game);
            draw_notes(&sdl.screen, cur_layout, game.chart, vis_latency);
            layout_foreground(&sdl.screen, cur_layout, &game);

            SDL_RenderPresent(sdl.screen.rend);

            Uint64 frame_time = SDL_GetTicksNS() - frame_start;
            if(frame_time < ns_per_frame) {
                SDL_DelayNS(ns_per_frame - frame_time);
            }
        }
    }

    write_conf("config/settings.txt", game.config, NUM_CONFIG);

    // this might be redundant now
    if(exit_code != 0) {
        cleanup_sdl(&sdl, &assets, &layout, &layout_small);
        terminate_log();
        return exit_code;
    }
    exited_normally = true;
    return exit_code;
}
