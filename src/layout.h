#ifndef LAYOUT_H
#define LAYOUT_H

#include "render.h"
#include "chart.h"
#include "game.h"
#include "config.h"

typedef struct rect rect_t;
typedef struct sdl sdl_t;
typedef struct game game_t;

enum note_colors {DEFAULT_NOTE_CLR, HYBRID_NOTE_CLR, CUSTOM_NOTE_CLR, WHITE_NOTE_CLR};

// graphical info about the layout of the screen/notes
typedef struct layout {
    int screen_width;
    int screen_height;

    int fontsize;
    int overlay_fontsize;

    int numkeys;

    int middle_width; // width of middle key
    int side_width; // width of other keys
    int note_height; // height of notes and also targets
    int target_ypercent; // vertical location of keys, integer from 0 to 100
    int spacing; // space between keys
    int tri_height;
    int tri_gap;
    int margin;

    int slider_ypercent;
    int slider_thickness;
    int slider_height;
    SDL_Color slider_bg;

    TTF_Font *font;
    TTF_Font *overlay_font;
    int overlay_alpha;

    //rect_t *targets;
    rect_t targets[MAX_KEYS];
    SDL_Color target_clr;
    SDL_Color pressed_clr;

    SDL_Color lane_alt_clr;

    // set by conf_layout() every frame
    int px_per_second;
    enum {JUDGMENT_DEFAULT, JUDGMENT_PERLANE, JUDGMENT_OFF} overlay_judgment;
    bool overlay_combo;
    enum note_colors note_colors;

    SDL_Color custom_clrs[MAX_KEYS];

    SDL_Color text_clr;

    int hybrid_outline_thickness;

    // config
    int conf_ypercent;
    // int conf_xpercent;
    int conf_left_xpercent;
    int conf_mid_xpercent;
    int conf_right_xpercent;
    int conf_preview; // how many settings above and below to also display in the menu
    int preview_offset;

    // status bar
    int stat_ypercent;
    int nowplaying_ypercent;

    int report_ypercent;

    int overlay_ypercent;

    int nowplaying_wrapwidth;

    int keybinds_ypercent;
} layout_t;

bool init_layout(layout_t *layout, TTF_Font *font, TTF_Font *overlay_font);
void cleanup_layout(layout_t *layout);

void conf_layout(layout_t *layout, conf_t *confs, int num);

void layout_foreground(screen_t *screen, layout_t *layout, game_t *game);
void layout_background(screen_t *screen, layout_t *layout, game_t *game);

#endif
