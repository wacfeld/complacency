#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "layout.h"
#include "game.h"
#include "eval.h"
#include "draw.h"
#include "input.h"
#include "lexer.h"
#include "log.h"
#include "util.h"

typedef enum key_state key_state_t;

void load_colors(layout_t *layout, const char *path) {
    int temp_clr[MAX_KEYS];

    FILE *fp = fopen(path, "r");
    if(fp == NULL) {
        log_msg("Could not open colors file %s for reading! Reverting to defaults\n", path);
        return;
    }

    file_t f = {.name=path, .line=0};
    if(setjmp(f.jumpbuf)) { // if any errors occur during parsing we jump back to here
        fclose(fp);
        fp = NULL;
        log_msg("Error occurred while loading colors! Reverting to defaults\n");
        return;
    }

    char buf[BUF_LEN];
    for(int i = 0; i < MAX_KEYS; i++) {
        if(readline(buf, BUF_LEN, fp, &f) == false) {
            parser_error(&f, "expected %d colors, received %d\n", MAX_KEYS, i);
        }

        int c = sscanf(buf, "%x", &temp_clr[i]);
        if(c != 1) {
            parser_error(&f, "expected hexadecimal color, received %s\n", buf);
        }
    }

    fclose(fp);
    fp = NULL;

    for(int i = 0; i < MAX_KEYS; i++) {
        int d = temp_clr[i];
        SDL_Color temp = {
            .r = d >> 16,
            .g = (d >> 8) & 0xFF,
            .b = d & 0xFF,
            .a = 255
        };
        layout->custom_clrs[i] = temp;
    }
}

bool init_layout(layout_t *layout, TTF_Font *font, TTF_Font *overlay_font) {
    // layout->targets = (rect_t *) malloc(sizeof(rect_t) * layout->numkeys);
    // if(layout->targets == NULL) {
    //     log_msg("Could not allocate layout->targets!\n");
    //     return false;
    // }

    init_targets(layout);

    layout->font = font;
    layout->overlay_font = overlay_font;

    load_colors(layout, "config/colors.txt");

    return true;
}

void cleanup_layout(layout_t *layout) {
    // free(layout->targets);
    // layout->targets = NULL;
    layout->font = NULL;
    layout->overlay_font = NULL;
}

// set conf variables in layout
void conf_layout(layout_t *layout, conf_t *confs, int num) {
    conf_t *note_speed = &confs[CONF_SPEED];
    layout->px_per_second = note_speed->val;

    conf_t *colors = &confs[CONF_COLORS];
    const char *str = colors->options[colors->val];
    if(streq(str, "SET BY CHART")) {
        layout->note_colors = DEFAULT_NOTE_CLR;
    } else if(streq(str, "HYBRID")) {
        layout->note_colors = HYBRID_NOTE_CLR;
    } else if(streq(str, "CUSTOM")) {
        layout->note_colors = CUSTOM_NOTE_CLR;
    } else {
        layout->note_colors = WHITE_NOTE_CLR;
    }

    conf_t *judgment = &confs[CONF_JUDGMENT];
    str = judgment->options[judgment->val];
    if(streq(str, "DEFAULT")) {
        layout->overlay_judgment = JUDGMENT_DEFAULT;
    } else if(streq(str, "PER LANE")) {
        layout->overlay_judgment = JUDGMENT_PERLANE;
    } else {
        layout->overlay_judgment = JUDGMENT_OFF;
    }

    conf_t *combo = &confs[CONF_COMBO];
    str = combo->options[combo->val];
    if(streq(str, "SHOW")) {
        layout->overlay_combo = true;
    } else {
        layout->overlay_combo = false;
    }
}

// stuff drawn underneath the notes
void layout_background(screen_t *screen, layout_t *layout, game_t *game) {
    draw_lines(screen, layout);
    //draw_lanes(screen, layout);

    draw_keymap(screen, layout, game);
}

// stuff drawn overtop the notes
void layout_foreground(screen_t *screen, layout_t *layout, game_t *game) {
    if(game->state == INTRO || game->state == PLAY || game->state == PAUSE) {
        draw_targets(screen, layout, game, true);
        draw_overlay(screen, layout, game);
    } else {
        draw_targets(screen, layout, game, false);
    }

    if(game->state == INTRO) {
        draw_conf(screen, layout, game);
        draw_keybinds(screen, layout, game);
    }

    if(game->state == REPORT) {
        draw_report(screen, layout, game);
    }

    if(game->state == PLAY || game->state == PAUSE || game->state == REPORT) {
        draw_nowplaying(screen, layout, game);
    }

    draw_status(screen, layout, game->status_clr, game->status_str, game->status_repeat);
}
