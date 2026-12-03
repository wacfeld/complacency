#include <SDL3/SDL.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <setjmp.h>

#include "chart.h"
#include "game.h"
#include "eval.h"
#include "parse.h"
#include "lexer.h"
#include "log.h"
#include "dict.h"
#include "chartdir.h"
#include "util.h"

// TODO add option to select chart from file dialog

// merges line_b into line_a
static void merge_lines(line_t *line_a, line_t *line_b, int numkeys) {
    for(int k = 0; k < numkeys; k++) {
        // NONE < TAP < HOLD
        if(line_a->notes[k].type != NONE && line_b->notes[k].type != NONE) {
            parser_warn(NULL, "key %d at time %d has multiple notes, overwriting\n", k, line_a->time);
        }
        if(line_a->notes[k].type < line_b->notes[k].type) {
            line_a->notes[k] = line_b->notes[k];
        }
    }
}

static int line_cmp(const void *a, const void *b) {
    const line_t *line_a = a, *line_b = b;
    return line_a->time < line_b->time ? -1 : line_a->time > line_b->time;
}

bool line_empty(line_t *line, int numkeys) {
    for(int k = 0; k < numkeys; k++) {
        if(line->notes[k].type != NONE) {
            return false;
        }
    }
    return true;
}

// sort lines by non-decreasing timestamp
// then merge all equal timestamps together
// then remove blank lines
void sort_and_merge(chart_t *chart) {
    // sort
    qsort(chart->lines, chart->len, sizeof(*chart->lines), line_cmp);

    // dedup
    int i=0;
    for(int j = 1; j < chart->len; j++) {
        if(chart->lines[i].time == chart->lines[j].time) {
            merge_lines(&chart->lines[i], &chart->lines[j], chart->numkeys);
        } else {
            i++;
            chart->lines[i] = chart->lines[j];
        }
    }
    chart->len = i+1;

    // remove blanks
    i = 0;
    for(int j = 0; j < chart->len; j++) {
        if(line_empty(&chart->lines[j], chart->numkeys)) {
            continue;
        }

        chart->lines[i] = chart->lines[j];
        i++;
    }
    chart->len = i;
}

int count_judgments(chart_t *chart) {
    int c = 0;
    for(int i = 0; i < chart->len; i++) {
        for(int k = 0; k < chart->numkeys; k++) {
            note_t *n = &chart->lines[i].notes[k];
            if(n->type != NONE) {
                c += 2;
            }
        }
    }
    return c;
}

void print_eval_count(chart_t *chart) {
    int holds=0, taps=0, judgments=0;
    for(int i = 0; i < chart->len; i++) {
        for(int k = 0; k < chart->numkeys; k++) {
            note_t *n = &chart->lines[i].notes[k];
            if(n->type == TAP) {
                taps++;
                judgments+=2;
            } else if(n->type == HOLD) {
                holds++;
                judgments+=2;
            }
        }
    }
    printf("there are %d taps, %d holds, and %d judgments\n", taps, holds, judgments);
}

// set chart keys, bpm, and fname
void prep_chart(chart_t *chart, char *path) {
    chart->numkeys = 7; // hardcoded
    chart->bpm = 60; // expected to be changed by user

    // put together fname
    char chartname[MAX_PATH_LEN];
    write_chartname(chartname, path);

    // .../charts/Song Name (Artist)/1-Normal.txt
    //           ^                  ^
    //           p                  q
    char *q = strrchr(path, '/');
    char *p = q-1;
    while(*p != '/') p--;
    int n = q-p-1;

    memcpy(chart->song, p+1, n);
    chart->song[n] = '\0';
    strcpy(chart->difficulty, chartname);
}

// initialize parser state variables
void prep_parser(chart_t *chart) {
    chart->temp_bpm = -1;
    chart->scope_ind = 0;
    SDL_Color temp = {.r=255, .g=255, .b=255, .a=255};
    for(int i = 0; i < MAX_KEYS; i++) {
        chart->start_clrs[i] = temp;
        chart->hold_clrs[i] = temp;
    }
    chart->hue_active = false;
    chart->disco_start = false;
    chart->disco_hold = false;
    chart->disco_brightness = 255;
    chart->forward_clearance = 0;
    chart->backward_clearance = 0;
    chart->backward_hold_clearance = 0;
    chart->truncate_gap = 0;
    chart->truncate_dur = DUR_NEW;
    chart->truncate_clr = CLR_NEW;
    chart->cur_group = 0;
    chart->truncate_group = -1;
    chart->holdtarget = -1;
    chart->holdtarget_absolute = true;
    chart->blendhsv = false;
}

bool parse_chart(chart_t *chart, char *path) {
    memset(chart, 0, sizeof(*chart));
    chart->end_time = -1;
    prep_chart(chart, path);

    // open file
    FILE *fp = fopen(path, "r");
    if(fp == NULL) {
        log_msg("Could not open chart file '%s'!\n", path);
        return false;
    }

    file_t f = {.name = path, .line = 0};

    if(setjmp(f.jumpbuf)) { // if any errors occur during parsing we jump back to here
        fclose(fp);
        cleanup_chart(chart);
        return false;
    }

    char buf[BUF_LEN];

    // count lines with notes in them
    int numlines = 0;
    while(readline(buf, BUF_LEN, fp, &f) != false) {
        if(line_contains_notes(buf)) {
            numlines++;
        }
    }
    numlines += 1; // plus one just in case

    // go back to beginning
    fseek(fp, 0, SEEK_SET);
    f.line = 0;
    
    // allocate notes array
    chart->lines = (line_t *) calloc(numlines, sizeof(line_t));
    if(chart->lines == NULL) {
        log_msg("Could not allocate chart->lines!\n");
        return false;
    }

    // clear notes array
    for(int i = 0; i < numlines; i++) {
        for(int k = 0; k < chart->numkeys; k++) {
            chart->lines[i].notes[k].type = NONE;
            chart->lines[i].notes[k].end = 0;
            chart->lines[i].notes[k].group = 0;
        }
    }

    // prep parser variables & dictionaries
    struct dicts dicts;
    init_dicts(&dicts);
    prep_parser(chart);

    // parse chart
    int i = 0;
    int time = 0;
    while(readline(buf, BUF_LEN, fp, &f) != false) {
        time = parse_line(chart, &i, time, buf, &dicts, &f);
        chart->len = i; // update len every loop for the handle_underscore() function
        chart->total_time = max(time, chart->total_time);
    }

    cleanup_dicts(&dicts);

    // sort lines by time and merge lines with the same time
    chart->len = i;
    sort_and_merge(chart);

    // prep chart for gameplay
    chart->loop = false;
    reset_chart(chart);

    // print_eval_count(chart);

    fclose(fp);
    fp = NULL;
    return true;
}

void cleanup_chart(chart_t *chart) {
    free(chart->lines);
    chart->lines = NULL;
}

// reset chart state variables
void reset_chart(chart_t *chart) {
    chart->cur_time = 0;

    if(chart->lines) {
        for(int i = 0; i < chart->len; i++) {
            for(int k = 0; k < chart->numkeys; k++) {
                chart->lines[i].eval[k].state = PENDING;
                chart->lines[i].eval[k].timing = 0;
                chart->lines[i].eval[k].hold_state = HOLD_PENDING;
            }
        }
    }

    for(int k = 0; k < chart->numkeys; k++) {
        chart->hold_to[k] = -1;
        chart->hold_ind[k] = -1;
    }

    for(int i = 0; i < NUM_RANKS; i++) {
        chart->rank_counts[i] = 0;
        chart->early_counts[i] = 0;
        chart->late_counts[i] = 0;
    }
    chart->combo = 0;
    chart->max_combo = 0;
    chart->timing_mean = 0;
    chart->timing_count = 0;
    chart->timing_m2 = 0;
    chart->last_eval = -1;

    chart->eval_ind = 0;
    chart->draw_ind = 0;
}

