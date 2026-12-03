#ifndef GAME_H
#define GAME_H

#include "chart.h"
#include "mysdl.h"
#include "layout.h"
#include "config.h"
#include "keybinds.h"

typedef struct sdl sdl_t;
typedef struct asset asset_t;
typedef struct layout layout_t;

typedef enum state {INTRO, PLAY, REPORT, PAUSE, QUIT} state_t;

typedef enum lane_state {OFF, PRESS, PRESS_HOLD} lane_state_t;

#define NUM_CONFIG 10
enum config {CONF_SONG, CONF_CHART, CONF_SEEK, CONF_LATENCY, CONF_VISUAL_LATENCY, CONF_SPEED, CONF_COLORS, CONF_JUDGMENT, CONF_COMBO, CONF_SURPRISE};

typedef struct game {
    sdl_t *sdl;
    asset_t *assets;
    layout_t *layout;

    // true/false flags for whether a keybinding is currently held
    bool keyboard_state[NUM_KEYBINDS];
    bool controller_state[NUM_KEYBINDS];
    uint16_t axis;

    // consult the above two arrays and determine whether a lane is off, just-pressed, or held
    lane_state_t lanes[MAX_KEYS];

    chart_t *chart;

    state_t state;
    
    conf_t config[NUM_CONFIG];
    int conf_ind;

    chart_dir chartdirs[MAX_CHARTDIRS];
    int num_chartdirs;

    int song_ind;
    int chart_ind;

    char status_str[512];
    SDL_Color status_clr;
    int status_repeat;

    char nowplaying[2050];

    char results_path[MAX_FIELD*2];
} game_t;

bool init_game(game_t *game, sdl_t *sdl, asset_t *assets, layout_t *layout, layout_t *layout_small);

void setup_intro(game_t *game);
void setup_play(game_t *game, bool resume);
void setup_pause(game_t *game);
void setup_report(game_t *game);

void seek_chart(chart_t *chart, int target);
void seek(MIX_Track *track, chart_t *chart, int seconds);
void update_chart(game_t *game);

void set_error_status(game_t *game, char *s);
void set_message_status(game_t *game, char *s);

void init_chartdir(game_t *game);

#endif
