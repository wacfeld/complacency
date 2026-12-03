#ifndef CHART_H
#define CHART_H

#include <SDL3/SDL.h>

#include "chartdir.h"

// each beat is made up of 1000 subdivisions
// a timestamp of 1500 would be one and a half beats into the chart
#define NUM_DIVISIONS 1000

#define NUM_RANKS 5
#define FAIL_RANK (NUM_RANKS-1)
#define PERFECT_RANK 0
#define MAX_KEYS 7

// #define MAX_NAME 512
#define MAX_FIELD 512

typedef struct note {
    enum {NONE=0, TAP=1, HOLD=2} type;
    int end;
    SDL_Color start_clr;
    SDL_Color hold_clr;
    int group;
} note_t;

typedef struct eval {
    // HIT simply means the note was hit in the capture window
    // it does not guarantee that the hit was not a fail
    enum {PENDING, HIT, MISS, SKIPPED} state;
    int rank;

    // if the note was hit, how many milliseconds early/late was it?
    int timing;

    // if the note was a hold note, was it held to completion?
    enum {HOLD_PENDING, HELD, HOLD_MISS} hold_state;
} eval_t;

typedef struct line {
    int time;
    note_t notes[MAX_KEYS];
    eval_t eval[MAX_KEYS];
} line_t;

typedef struct chart {
    int numkeys;
    double bpm;

    // used to display now-playing string as well as name results file
    char song[MAX_PATH_LEN];
    char difficulty[MAX_PATH_LEN];

    // note info
    line_t *lines;
    int len; // the length of the above arrays

    int total_time; // at what time (in subdivisions) does the last note end?
    int end_time; // when should gameplay end? (if -1, will end when the song ends)

    // when -1, no hold is active for that key
    // otherwise, contains timestamp that the active hold note ends at
    int hold_to[MAX_KEYS];
    // the index of the active hold note
    int hold_ind[MAX_KEYS];

    int cur_time; // current time in subdivisions
    int eval_ind; // the index from which we continue evaluation every time evaluate() is called
    bool loop;

    // stats
    // all notes, hold or tap, are worth 2 judgments
    // only the first judgment of a note can be given a timing (some misses may still be timingless)
    //
    // the result is that rank_counts, combo, and max_combo double-count all their notes,
    // whereas early_counts and late_counts do not
    int rank_counts[NUM_RANKS];
    int early_counts[NUM_RANKS];
    int late_counts[NUM_RANKS];
    int combo;
    int max_combo;

    int last_eval; // used by the overlay

    double timing_mean;
    int timing_count;
    double timing_m2;

    // used exclusively by the drawer
    int draw_ind;

    // below are variables used exclusively by the parser because i'm lazy
    double temp_bpm;

    int scope_ind; // from what index should handle_underscore() search?

    bool hue_active;
    float hue;
    float hueshift;

    SDL_Color start_clrs[MAX_KEYS];
    SDL_Color hold_clrs[MAX_KEYS];

    bool disco_start;
    bool disco_hold;
    int disco_brightness;

    // how large of a buffer zone should handle_underscore() require a note to have?
    int forward_clearance; // in the future
    int backward_clearance; // in the past
    int backward_hold_clearance; // in the past, for the end of hold notes only
    
    // how much space to leave between a truncated hold note and the new note
    int truncate_gap;
    // which note to get the duration from
    enum {DUR_NEW, DUR_OLD, DUR_LONGER, DUR_SHORTER} truncate_dur;
    // which note to get the color from
    enum {CLR_NEW, CLR_OLD, CLR_MIX, CLR_BLEND, CLR_BLEND_BODY, CLR_BLEND_START} truncate_clr;

    // which group(s) can truncate target? (-1 means all)
    int truncate_group;

    // what group is the parser currently setting notes to? (defaults to 0)
    int cur_group;

    int holdtarget;
    bool holdtarget_absolute;

    bool blendhsv;
} chart_t;

bool parse_chart(chart_t *chart, char *path);
void cleanup_chart(chart_t *chart);
void reset_chart(chart_t *chart);

int count_judgments(chart_t *chart);

#endif
