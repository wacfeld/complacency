#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#include "draw.h"
#include "eval.h"

// get the y-coordinate of the top of the target rectangles
static inline int get_target_y(layout_t *layout) {
    return layout->target_ypercent * layout->screen_height / 100 - layout->note_height / 2;
}

void init_targets(layout_t *layout) {
    rect_t *targets = layout->targets;

    int halfwidth = layout->screen_width / 2;
    int numkeys = layout->numkeys;
    int h = numkeys/2;

    int y = get_target_y(layout);

    int midx = halfwidth - layout->middle_width/2;

    SDL_Color clr = layout->target_clr;

    // middle rectangle
    targets[h] = make_rect(
        midx,
        y,
        layout->middle_width,
        layout->note_height,
        clr
    );

    // side rectangles
    for(int i = 0; i < h; i++) {
        int d = h - i;

        targets[i] = make_rect(
            midx - d * (layout->spacing + layout->side_width),
            y,
            layout->side_width,
            layout->note_height,
            clr
        );

        targets[h+d] = make_rect(
            midx + layout->middle_width + d * layout->spacing + (d-1) * layout->side_width,
            y,
            layout->side_width,
            layout->note_height,
            clr
        );
    }
}

void update_draw_ind(chart_t *chart) {
    int numkeys = chart->numkeys;

    // move draw_ind forward until we see A. a tap note pending evaluation or B. a hold note that hasn't ended yet
    int ind = chart->draw_ind;
    while(ind < chart->len) {
        for(int k = 0; k < numkeys; k++) {
            if(chart->lines[ind].notes[k].type == TAP && chart->lines[ind].eval[k].state == PENDING) {
                chart->draw_ind = ind;
                return;
            }
            if(chart->lines[ind].notes[k].type == HOLD && chart->lines[ind].notes[k].end >= chart->cur_time) {
                chart->draw_ind = ind;
                return;
            }
        }
        ind++;
    }

    chart->draw_ind = ind;
}

SDL_Color divide_brightness(SDL_Color clr, int d) {
    clr.r /= d;
    clr.g /= d;
    clr.b /= d;
    return clr;
}

#define max(a, b) ((a) > (b) ? (a) : (b))
SDL_Color cap_brightness(SDL_Color clr, int b) {
    int max = max(clr.r, max(clr.g, clr.b));
    if(max > b) {
        clr.r = clr.r * b / max;
        clr.g = clr.g * b / max;
        clr.b = clr.b * b / max;
    }
    return clr;
}

void draw_hold(screen_t *screen, layout_t *layout, chart_t *chart, int k, int y, int y_end, SDL_Color start_clr, SDL_Color hold_clr) {
    int x = layout->targets[k].rect.x;
    int w = (k == chart->numkeys / 2) ? layout->middle_width : layout->side_width;
    int h_ends = layout->note_height;
    int h_body = y - y_end - h_ends;

    SDL_Color body_clr = divide_brightness(hold_clr, 2);

    rect_t body = make_rect(x, y_end + h_ends, w, h_body, body_clr);
    rect_t start = make_rect(x, y, w, h_ends, start_clr);
    rect_t end = make_rect(x, y_end, w, h_ends, hold_clr);

    render_rectangle(screen, &body, true);
    render_rectangle(screen, &end, true);

    if(layout->note_colors == HYBRID_NOTE_CLR) {
        rect_t outline = start;
        SDL_Color outline_clr = layout->custom_clrs[k];
        outline.clr = outline_clr;

        render_rectangle(screen, &outline, true);

        shrink_rect(&start, layout->hybrid_outline_thickness);
    }

    render_rectangle(screen, &start, true);
}

void draw_tap(screen_t *screen, layout_t *layout, chart_t *chart, int k, int y, SDL_Color clr) {
    int x = layout->targets[k].rect.x;
    int w = (k == chart->numkeys / 2) ? layout->middle_width : layout->side_width;
    int h = layout->note_height;

    rect_t rect = make_rect(x, y, w, h, clr);

    if(layout->note_colors == HYBRID_NOTE_CLR) {
        rect_t outline = rect;
        SDL_Color outline_clr = layout->custom_clrs[k];
        outline.clr = outline_clr;

        render_rectangle(screen, &outline, true);

        shrink_rect(&rect, layout->hybrid_outline_thickness);
    }

    render_rectangle(screen, &rect, true);
}

int get_y(layout_t *layout, chart_t *chart, int y_now, int now, int time) {
    int ms = (now - time) * 60 / chart->bpm;
    int d = ms * layout->px_per_second / 1000;
    return y_now + d;
}

SDL_Color get_note_clr(layout_t *layout, int k, note_t *note, SDL_Color *hold_clr) {
    SDL_Color clr = {.r=255, .g=255, .b=255, .a=255};

    if(layout->note_colors == WHITE_NOTE_CLR) {
        if(hold_clr) *hold_clr = clr;
    }

    else if(layout->note_colors == CUSTOM_NOTE_CLR) {
        clr = layout->custom_clrs[k];
        if(hold_clr) *hold_clr = clr;
    }

    else if(layout->note_colors == HYBRID_NOTE_CLR) {
        //clr = divide_brightness(note->start_clr, 3);
        //if(hold_clr) *hold_clr = divide_brightness(note->hold_clr, 3);
        clr = cap_brightness(note->start_clr, 128);
        if(hold_clr) *hold_clr = cap_brightness(note->hold_clr, 128);
    }

    else { // SET BY CHART
        clr = note->start_clr;
        if(hold_clr) *hold_clr = note->hold_clr;
    }

    return clr;
}

void draw_notes(screen_t *screen, layout_t *layout, chart_t *chart, int vis_latency) {
    // can occur (during surprise mode) that the is destroyed and then fails to be reloaded
    if(chart->lines == NULL) {
        return;
    }

    update_draw_ind(chart);

    int now = chart->cur_time + vis_latency;

    int y_now = get_target_y(layout);
    int numkeys = chart->numkeys;

    int num_loops = 0;
    int i = chart->draw_ind;
    while(num_loops < 100) {
        // check if reached end of chart
        if(i == chart->len) {
            if(chart->loop) {
                now -= chart->total_time;
                i = 0;
                num_loops++;
            } else {
                break;
            }
        }

        // calculate y-value of notes of this index
        int time = chart->lines[i].time;
        int y = get_y(layout, chart, y_now, now, time);
        
        // cap at the target line
        if(y > y_now) {
            y = y_now;
        }

        // stop if we've run off the edge of the screen
        if(y + layout->note_height < 0) {
            break;
        }

        // go through all the notes at this index and draw them
        for(int k = 0; k < numkeys; k++) {
            if(chart->lines[i].notes[k].type == HOLD) {
                SDL_Color hold_clr;
                SDL_Color clr = get_note_clr(layout, k, &chart->lines[i].notes[k], &hold_clr);

                int end = chart->lines[i].notes[k].end;
                int y_end = get_y(layout, chart, y_now, now, end);

                if(y_end <= y_now) {
                    draw_hold(screen, layout, chart, k, y, y_end, clr, hold_clr);
                }
            }
            else if(chart->lines[i].notes[k].type == TAP) {
                if(chart->lines[i].eval[k].state == PENDING || num_loops > 0) {
                    SDL_Color clr = get_note_clr(layout, k, &chart->lines[i].notes[k], NULL);

                    draw_tap(screen, layout, chart, k, y, clr);
                }
            }
        }

        i++;
    }
}

void draw_keymap(screen_t *screen, layout_t *layout, game_t *game) {
    for(int i = 0; i < layout->numkeys; i++) {
        if(game->lanes[i] != OFF) {
            int x = layout->targets[i].rect.x;
            int w = (i == layout->numkeys/2) ? layout->middle_width : layout->side_width;
            x -= layout->spacing/2;
            w += layout->spacing;
            int h = layout->targets[0].rect.y + layout->note_height;
            rect_t rect = make_rect(x, 0, w, h, layout->pressed_clr);
            render_rectangle(screen, &rect, true);
        }
    }
}

void draw_slider(screen_t *screen, layout_t *layout, int k, int timing) {
    SDL_Color fg = eval_clr[rank_timing(timing)];
    int y = layout->screen_height * layout->slider_ypercent / 100;
    int left = layout->targets[k].rect.x;
    int w = layout->targets[k].rect.w;

    int text_x = left + w/2;
    int text_y = y - layout->slider_height * 3;

    rect_t slider = {
        .rect = {
            .x = left,
            .y = y - layout->slider_thickness / 2,
            .w = w,
            .h = layout->slider_thickness
        },
        .clr = layout->slider_bg
    };
    render_rectangle(screen, &slider, true);

    int x = left + w * (timing + capture_window) / (2 * capture_window);

    rect_t bar = {
        .rect = {
            .x = x - layout->slider_thickness/2,
            .y = y - layout->slider_height / 2,
            .w = layout->slider_thickness,
            .h = layout->slider_height
        },
        .clr = fg
    };
    render_rectangle(screen, &bar, true);

    char text[20];
    sprintf(text, "%+dms", timing);
    render_text(screen, layout->font, text, fg, text_x, text_y, ALIGN_CENTER);
}

void draw_eval(screen_t *screen, layout_t *layout, int k, const note_t *note, const eval_t *eval) {
    int y = layout->screen_height * layout->slider_ypercent / 100;
    int left = layout->targets[k].rect.x;
    int w = layout->targets[k].rect.w;

    int text_x = left + w/2;
    int text_y = y - layout->slider_height * 3;

    if(eval->state == PENDING) {
        return;
    }

    else if(eval->state == MISS) {
        render_text(screen, layout->font, "MISS", eval_clr[FAIL_RANK], text_x, text_y, ALIGN_CENTER);
    }

    // HIT
    else {
        if(note->type == TAP) {
            draw_slider(screen, layout, k, eval->timing);
        }

        // HOLD
        else {
            if(eval->hold_state == HOLD_MISS) {
                render_text(screen, layout->font, "MISS", eval_clr[FAIL_RANK], text_x, text_y, ALIGN_CENTER);
            }

            // HOLD_PENDING or HELD
            // otherwise display slider from the start of the hold
            else {
                draw_slider(screen, layout, k, eval->timing);
            }
        }
    }
}

// returns -1 if pending or skipped, otherwise returns a number from 0 to NUM_RANKS-1
int get_eval_rank(note_t *note, eval_t *e) {
    if(e->state == PENDING || e->state == SKIPPED) {
        return -1;
    }

    else if(e->state == MISS) {
        return FAIL_RANK;
    }

    // HIT
    else {
        if(note->type == TAP) {
            return rank_timing(e->timing);
        }

        // HOLD
        else {
            if(e->hold_state == HOLD_PENDING || e->hold_state == HELD) {
                return rank_timing(e->timing);
            }

            // HOLD_MISS
            else {
                return FAIL_RANK;
            }
        }
    }
}

SDL_Color get_eval_clr(note_t *note, eval_t *e) {
    int r = get_eval_rank(note, e);
    if(r == -1) {
        return pending_clr;
    }
    else {
        return eval_clr[r];
    }
}

void draw_lanes(screen_t *screen, layout_t *layout) {
    for(int k = 0; k < layout->numkeys; k++) {
        if(k % 2 == 1) {
            continue;
        }

        int x = layout->targets[k].rect.x - layout->spacing/2;
        int w = layout->targets[k].rect.w + layout->spacing;
        int h = layout->targets[0].rect.y + layout->note_height;

        rect_t rect = make_rect(x, 0, w, h, layout->lane_alt_clr);
        render_rectangle(screen, &rect, true);
    }
}

// draw separating lines between every key to help with readability
void draw_lines(screen_t *screen, layout_t *layout) {
    SDL_Color clr = {.r=255, .g=255, .b=255, .a=128};
    //SDL_Color clr = layout->target_clr;

    for(int k = 1; k < layout->numkeys; k++) {
        int x1 = layout->targets[k-1].rect.x + layout->targets[k-1].rect.w;
        int x2 = layout->targets[k].rect.x;
        int x = (x1+x2)/2;
        int y = 0;
        int h = layout->targets[0].rect.y - layout->note_height/2;
        int w = 1;
        rect_t rect = make_rect(x, y, w, h, clr);
        render_rectangle(screen, &rect, true);
    }

    rect_t left = make_rect(layout->targets[0].rect.x-layout->spacing/2, 0, 1, layout->targets[0].rect.y - layout->note_height/2, clr);
    rect_t right = make_rect(layout->targets[layout->numkeys-1].rect.x + layout->targets[layout->numkeys-1].rect.w + layout->spacing/2, 0, 1, layout->targets[0].rect.y - layout->note_height/2, clr);
    render_rectangle(screen, &left, true);
    render_rectangle(screen, &right, true);
}

void draw_overlay(screen_t *screen, layout_t *layout, game_t *game) {
    chart_t *chart = game->chart;
    int y0 = layout->screen_height * layout->overlay_ypercent / 100;

    if(layout->overlay_judgment == JUDGMENT_PERLANE) {
        for(int k = 0; k < layout->numkeys; k++) {
            int ind = get_latest_eval_ind(game, k);
            if(ind == -1) {
                continue;
            }

            eval_t *e = &chart->lines[ind].eval[k];
            note_t *n = &chart->lines[ind].notes[k];
            int r = get_eval_rank(n, e);
            if(r == -1) {
                continue;
            }

            char str[2] = {eval_letter[r], '\0'};
            SDL_Color clr = eval_clr[r];
            clr.a = layout->overlay_alpha;

            int x = layout->targets[k].rect.x + layout->targets[k].rect.w/2;

            render_text(screen, layout->overlay_font, str, clr, x, y0, ALIGN_CENTER);
        }
    }
    else if(layout->overlay_judgment == JUDGMENT_DEFAULT) {
        if(chart->last_eval != -1) {
            int r = chart->last_eval;
            char str[2] = {eval_letter[r], '\0'};
            SDL_Color clr = eval_clr[r];
            clr.a = layout->overlay_alpha;

            int x = layout->screen_width / 2;
            render_text(screen, layout->overlay_font, str, clr, x, y0, ALIGN_CENTER);
        }
    }

    if(layout->overlay_combo) {
        int combo = game->chart->combo;
        if(combo >= 10) {
            char str[100];
            sprintf(str, "%d", combo);
            SDL_Color white = {.r=255, .g=255, .b=255, .a=layout->overlay_alpha};

            int x = layout->screen_width / 2;
            int y = y0 - 4 * layout->overlay_fontsize / 3;
            render_text(screen, layout->overlay_font, str, white, x, y, ALIGN_CENTER);
        }
    }
}

void draw_targets(screen_t *screen, layout_t *layout, game_t *game, bool eval) {
    chart_t *chart = game->chart;

    for(int k = 0; k < layout->numkeys; k++) {
        SDL_Color clr;
        eval_t *e = NULL;
        note_t *n = NULL;
        if(eval && chart->lines != NULL) {
            int ind = get_latest_eval_ind(game, k);
            if(ind == -1) {
                clr = pending_clr;
            } else {
                n = &chart->lines[ind].notes[k];
                e = &chart->lines[ind].eval[k];
                clr = get_eval_clr(n, e);
            }
        } else {
            clr = pending_clr;
        }

        layout->targets[k].clr = clr;
        render_rectangle(screen, &layout->targets[k], false);

        // make the rectangle thicker
        if(game->lanes[k] != OFF) {
            rect_t rect = layout->targets[k];
            rect.rect.x++;
            rect.rect.y++;
            rect.rect.w -= 2;
            rect.rect.h -= 2;
            render_rectangle(screen, &rect, false);
        }

        if(eval && e != NULL) {
            draw_eval(screen, layout, k, n, e);
        }
    }
}

static inline bool conf_leftmost(conf_t *conf) {
    if(conf->type == TIME || conf->type == NUMBER) {
        return conf->val == conf->min;
    }
    else {
        return conf->val == 0;
    }
}

static inline bool conf_rightmost(conf_t *conf) {
    if(conf->type == TIME || conf->type == NUMBER) {
        return conf->val == conf->max;
    }
    else {
        return conf->val == conf->num_options - 1;
    }
}

// format and render a setting's name and value at the given coordinates
void draw_name_value_pair(screen_t *screen, game_t *game, SDL_Color clr, TTF_Font *font, int x0, int x1, int y, conf_t *conf, int tri_size, int tri_gap) {
    render_text(screen, font, conf->name, clr, x0, y, ALIGN_RIGHT);

    char val_str[1024];
    if(conf->type == NUMBER) {
        sprintf(val_str, "%d", conf->val);
    }
    else if(conf->type == TIME) {
        int hour = conf->val / 3600;
        int minute = (conf->val / 60) % 60;
        int second = conf->val % 60;
        
        if(hour == 0) {
            sprintf(val_str, "%d:%02d", minute, second);
        } else {
            sprintf(val_str, "%d:%02d:%02d", hour, minute, second);
        }
    }
    else { // LIST
        if(conf->num_options != 0) {
            sprintf(val_str, "%s", conf->options[conf->val]);
        } else {
            sprintf(val_str, "N/A");
        }
    }

    int width_right = render_text(screen, font, val_str, clr, x1, y, ALIGN_LEFT);

    if(tri_size > 0) {
        SDL_Color active_clr = clr;
        SDL_Color inactive_clr = active_clr;
        inactive_clr.a /= 3;

        int b = tri_size, h = tri_size;
        int x_tri = x1 - tri_gap;
        int y_tri = y + tri_size/2;

        clr = (conf_leftmost(conf)) ? inactive_clr : active_clr;
        render_triangle_cardinal(screen, x_tri, y_tri, b, h, LEFT, clr);
        x_tri = x1 + width_right + tri_gap;
        clr = (conf_rightmost(conf)) ? inactive_clr : active_clr;
        render_triangle_cardinal(screen, x_tri, y_tri, b, h, RIGHT, clr);
    }
}

void draw_info(screen_t *screen, game_t *game, SDL_Color clr, TTF_Font *font, int x, int y, conf_t *conf) {
    char *s;
    if(conf->type == LIST) {
        s = conf->info[conf->val];
    }
    else {
        s = conf->info[0];
    }

    if(*s != '\0') {
        render_text_smart(screen, font, s, clr, x, y, ALIGN_RIGHT, ALIGN_CENTER, 0, TTF_HORIZONTAL_ALIGN_RIGHT);
        // render_text(screen, font, s, clr, x, y, ALIGN_RIGHT);
    }
}

void draw_conf(screen_t *screen, layout_t *layout, game_t *game) {
    // prep
    SDL_Color active_clr = layout->text_clr;
    SDL_Color inactive_clr = active_clr;
    inactive_clr.a /= 3;


    int x0 = layout->screen_width * layout->conf_left_xpercent / 100;
    int x1 = layout->screen_width * layout->conf_mid_xpercent / 100;
    int x2 = layout->screen_width * layout->conf_right_xpercent / 100;
    int y0 = layout->screen_height * layout->conf_ypercent / 100;

    TTF_Font *font = layout->font;
    int fs = layout->fontsize;
    int offset = layout->preview_offset;

    int n = layout->conf_preview;
    int ind = game->conf_ind;

    // draw active setting
    draw_name_value_pair(screen, game, active_clr, font, x0, x1, y0, &game->config[ind], layout->tri_height, layout->tri_gap);

    // draw info for active setting
    draw_info(screen, game, active_clr, font, x2, y0 + fs/2, &game->config[ind]);

    // draw above settings
    int y = y0;
    for(int i = 0; i < n; i++) {
        ind--;
        y -= offset;
        if(ind < 0) break;
        draw_name_value_pair(screen, game, inactive_clr, font, x0, x1, y, &game->config[ind], 0, 0);
    }

    // draw below settings
    ind = game->conf_ind;
    y = y0;
    for(int i = 0; i < n; i++) {
        ind++;
        y += offset;
        if(ind >= NUM_CONFIG) break;
        draw_name_value_pair(screen, game, inactive_clr, font, x0, x1, y, &game->config[ind], 0, 0);
    }
}

void draw_keybinds(screen_t *screen, layout_t *layout, game_t *game) {
    const char *s;
    int y = layout->screen_height * layout->keybinds_ypercent / 100;

    for(int k = 0; k < MAX_KEYS; k++) {
        int x = layout->targets[k].rect.x + layout->targets[k].rect.w/2;
        s = SDL_GetKeyName(SDL_SCANCODE_TO_KEYCODE(kb_bindings[k]));

        render_text(screen, layout->font, s, layout->text_clr, x, y, ALIGN_CENTER);
    }
}

void draw_report(screen_t *screen, layout_t *layout, game_t *game) {
    // unpack
    int fs = layout->fontsize;
    //char letters[] = {'S', 'A', 'B', 'C', 'F'};
    int *rank_counts = game->chart->rank_counts;
    int *early_counts = game->chart->early_counts;
    int *late_counts = game->chart->late_counts;

    int leftx = layout->targets[0].rect.x;
    int midx = layout->screen_width / 2;
    int rightx = layout->targets[layout->numkeys-1].rect.x + layout->side_width;


    SDL_Color white = {.r=255, .g=255, .b=255, .a=255};

    char str[50];
    int y0 = layout->screen_height * layout->report_ypercent / 100;
    int y = y0;

    // rank early/late/totals
    render_text(screen, layout->font, "EARLY  LATE TOTAL", white, midx - layout->margin, y, ALIGN_RIGHT);
    y += fs;

    for(int i = 0; i < NUM_RANKS; i++) {
        sprintf(str, "%c", eval_letter[i]);
        render_text(screen, layout->font, str, eval_clr[i], leftx, y, ALIGN_LEFT);

        sprintf(str, "%4d  %4d  %4d", early_counts[i], late_counts[i], rank_counts[i]);
        render_text(screen, layout->font, str, white, midx - layout->margin, y, ALIGN_RIGHT);

        y += fs;
    }
    //y += fs;

    // mean, stddev, max combo
    double mean = game->chart->timing_mean;
    //double stddev = sqrt(game->chart->timing_m2 / game->chart->timing_count);
    int max_combo = game->chart->max_combo;
    int max_possible_combo = count_judgments(game->chart);

    // numerical rank, letter rank
    double avg_rank = get_avg_rank(game->chart->rank_counts);
    int rank = avg_rank;
    if(rank < 0) rank = 0;
    if(rank > NUM_RANKS-1) rank = NUM_RANKS - 1;
    rank = NUM_RANKS - 1 - rank; // get_avg_rank() is inverted so we invert it again

    char whole[10], frac[10];
    score_str(avg_rank, whole, frac);

    // newline wrapping has different spacing compared to just adding fontsize to y
    y = y0 + fs;
    render_text(screen, layout->font, "MEAN", white, midx + layout->margin, y, ALIGN_LEFT);
    if(game->chart->timing_count == 0) {
        sprintf(str, "N/A");
    } else {
        sprintf(str, "%+.2f ms", mean);
    }
    render_text(screen, layout->font, str, white, rightx, y, ALIGN_RIGHT);

    y += fs;
    render_text(screen, layout->font, "STD. DEV.", white, midx + layout->margin, y, ALIGN_LEFT);
    if(game->chart->timing_count == 0) {
        sprintf(str, "N/A");
    } else {
        double stddev = sqrt(game->chart->timing_m2 / game->chart->timing_count);
        sprintf(str, "%.2f ms", stddev);
    }
    render_text(screen, layout->font, str, white, rightx, y, ALIGN_RIGHT);

    y += fs;
    render_text(screen, layout->font, "MAX COMBO", white, midx + layout->margin, y, ALIGN_LEFT);
    sprintf(str, "%d/%d", max_combo, max_possible_combo);
    render_text(screen, layout->font, str, white, rightx, y, ALIGN_RIGHT);

    y += fs;
    render_text(screen, layout->font, "SCORE", white, midx + layout->margin, y, ALIGN_LEFT);
    sprintf(str, "%s.%s/4", whole, frac);
    render_text(screen, layout->font, str, white, rightx, y, ALIGN_RIGHT);

    y += fs;
    render_text(screen, layout->font, "RANK", white, midx + layout->margin, y, ALIGN_LEFT);
    sprintf(str, "%c", eval_letter[rank]);
    render_text(screen, layout->font, str, eval_clr[rank], rightx, y, ALIGN_RIGHT);
}

void draw_nowplaying(screen_t *screen, layout_t *layout, game_t *game) {
    int y = layout->screen_height * layout->nowplaying_ypercent / 100;
    int x = layout->screen_width / 2;

    SDL_Color white = {.r=255, .g=255, .b=255, .a=255};
    render_text_smart(screen, layout->font, game->nowplaying, white, x, y, ALIGN_CENTER, ALIGN_BOTTOM, layout->nowplaying_wrapwidth, TTF_HORIZONTAL_ALIGN_CENTER);
}

void draw_status(screen_t *screen, layout_t *layout, SDL_Color clr, char *s, int repeat) {
    int y = layout->screen_height * layout->stat_ypercent / 100 + layout->fontsize;
    int x = layout->screen_width / 2;

    char temp[200];
    if(repeat > 0) {
        sprintf(temp, "%s (%d)", s, repeat);
    }
    else {
        strcpy(temp, s);
    }

    render_text_smart(screen, layout->font, temp, clr, x, y, ALIGN_CENTER, ALIGN_BOTTOM, 0, TTF_HORIZONTAL_ALIGN_CENTER);
}
