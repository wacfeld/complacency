#include <stdlib.h>
#include <string.h>
#include <limits.h>

#include "parse.h"
#include "dict.h"
#include "decide.h"
#include "lexer.h"
#include "commands.h"
#include "color.h"
#include "util.h"

typedef enum {INVALID, NOTES, GOTO, LABEL, RESET, COLOR, CLEARANCE, TRUNCATE, TIME, END, BPM, TEMPBPM, HUE, GROUP, HOLDTARGET, BLENDMODE} line_type;
typedef enum {TAP_NOTE, HOLD_NOTE} note_type;

static const struct {const char *str; line_type type;} commands[] = {
    {.str="goto", .type=GOTO},
    {.str="reset", .type=RESET},
    {.str="color", .type=COLOR},
    {.str="hue", .type=HUE},
    {.str="clearance", .type=CLEARANCE},
    {.str="truncate", .type=TRUNCATE},
    {.str="group", .type=GROUP},
    {.str="holdtarget", .type=HOLDTARGET},
    {.str="blendmode", .type=BLENDMODE},
    {.str="bpm", .type=BPM},
    {.str="tempbpm", .type=TEMPBPM},
    {.str="time", .type=TIME},
    {.str="end", .type=END}
};
static const int num_commands = sizeof(commands) / sizeof(*commands);

void init_dicts(struct dicts *dicts) {
    dicts->labels = make_dict(sizeof(int));
    dicts->decisions = make_dict(sizeof(decision_t));
}

void cleanup_dicts(struct dicts *dicts) {
    destroy_dict(&dicts->labels);
    destroy_dict(&dicts->decisions);
}

// s is the first space-separated word in the line
line_type get_line_type(char *s) {
    if(all_digits(s)) {
        return NOTES;
    }

    for(int i = 0; i < num_commands; i++) {
        if(streq(commands[i].str, s)) {
            return commands[i].type;
        }
    }

    if(islabel(s)) {
        return LABEL;
    }

    else {
        return INVALID;
    }
}

// solely for use by parse_chart()
bool line_contains_notes(char *line) {
    char *tok = strtok(line, delim);
    line_type type = get_line_type(tok);
    return type == NOTES;
}

note_type get_note_type(char *s) {
    if(strchr(s, '~') != NULL) {
        return HOLD_NOTE;
    }
    return TAP_NOTE;
}

// when truncation happens, we sometimes have to further adjust the duration and color
void handle_truncation(chart_t *chart, int time, note_t *note, truncate_t *info, file_t *f) {
    // duration
    if(note->type == HOLD) {
        if(chart->truncate_dur == DUR_NEW) {
            // do nothing
        }
        else if(chart->truncate_dur == DUR_OLD) {
            note->end = info->end;
        }
        else if(chart->truncate_dur == DUR_LONGER) {
            if(note->end < info->end) note->end = info->end;
        }
        else if(chart->truncate_dur == DUR_SHORTER) {
            if(note->end > info->end) note->end = info->end;
        }
    }

    // color
    if(chart->truncate_clr == CLR_NEW) {
        // do nothing
    }
    else if(chart->truncate_clr == CLR_OLD) {
        note->start_clr = info->clr;
        note->hold_clr = info->clr;
    }
    else if(chart->truncate_clr == CLR_MIX) {
        note->hold_clr = info->clr;
    }
    else if(chart->truncate_clr == CLR_BLEND) {
        note->start_clr = blend(note->start_clr, info->clr, chart->blendhsv);
        note->hold_clr = blend(note->hold_clr, info->clr, chart->blendhsv);
    }
    else if(chart->truncate_clr == CLR_BLEND_BODY) {
        note->hold_clr = blend(note->hold_clr, info->clr, chart->blendhsv);
    }
    else if(chart->truncate_clr == CLR_BLEND_START) {
        note->start_clr = blend(note->start_clr, info->clr, chart->blendhsv);
        note->hold_clr = info->clr;
    }
}

// read the (possibly empty) string following a '~' and convert it to a hold duration
int get_dur(const char *str, chart_t *chart, int time, int delta, dict_t *labels, file_t *f) {
    // implicit duration of current line delta
    if(*str == '\0') {
        return delta; // delta has already been passed through convertbpm()
    }

    else {
        // label
        if(isident(str)) {
            int *ts = (int *) lookup(labels, str);
            if(ts == NULL) {
                parser_error(f, "error when processing hold duration: label \"%s\" not defined\n", str);
            }
            return *ts - time;
        }

        // numeric duration
        else if(all_digits(str)) {
            int dur;
            sscanf(str, "%d", &dur);
            return convertbpm(chart, dur); // since we're parsing a new number, we have to convert it
        }

        else {
            parser_error(f, "expected label or non-negative duration, received \"%s\"\n", str);
            return -1; // never runs
        }
    }
}

void set_note_dur(chart_t *chart, int i, int k) {
    note_t *note = &chart->lines[i].notes[k];
    int time = chart->lines[i].time;

    if(note->type != HOLD) return;
    if(chart->holdtarget == -1) return;

    int target = chart->holdtarget_absolute ? chart->holdtarget : time + chart->holdtarget;

    int nearest_time = INT_MAX;

    // find the earliest note after the current one in lane k
    for(int j = chart->scope_ind; j < i; j++) {
        if(chart->lines[j].notes[k].type != NONE) {
            int t = chart->lines[j].time;
            if(time <= t) {
                nearest_time = min(nearest_time, t);
            }
        }
    }

    // no notes ahead of us
    if(nearest_time == INT_MAX) {
        note->end = target;
    }

    // extend current note as far as possible without exceeding target, and leaving a gap if necessary
    int new_end = min(target, nearest_time - chart->truncate_gap);

    // never shorten the note
    note->end = max(new_end, note->end);
}

void set_note_clr(chart_t *chart, note_t *note, int k) {
    // decide note color
    if(chart->disco_start && chart->disco_hold) { // if both disco_start and disco_hold set, make them match each other
        SDL_Color clr = random_color();
        clr = adjust_brightness(clr, chart->disco_brightness);
        //clr.a = chart->disco_alpha;
        note->start_clr = clr;
        note->hold_clr = clr;
    }
    else {
        if(chart->disco_start) {
            SDL_Color clr = random_color();
            clr = adjust_brightness(clr, chart->disco_brightness);
            //clr.a = chart->disco_alpha;
            note->start_clr = clr;
        }
        else {
            note->start_clr = chart->start_clrs[k];
        }

        if(chart->disco_hold) {
            SDL_Color clr = random_color();
            clr = adjust_brightness(clr, chart->disco_brightness);
            //clr.a = chart->disco_alpha;
            note->hold_clr = clr;
        }
        else {
            note->hold_clr = chart->hold_clrs[k];
        }
    }
}

void parse_note(chart_t *chart, int time, int delta, int i, char *tok, struct dicts *dicts, file_t *f) {
    dict_t *decisions = &dicts->decisions;
    dict_t *labels = &dicts->labels;
    int nk = chart->numkeys;

    note_type type = get_note_type(tok);
    int k;

    truncate_t info;
    info.truncated = false;

    // decide tap note
    if(type == TAP_NOTE) {
        k = decide(tok, decisions, chart, time, 0, &info, f);
        if(k == -1) {
            return;
        }
        parser_assert(f, 0 <= k && k < nk, "key must be number between 0 and %d, received %d\n", nk-1, k);

        chart->lines[i].notes[k].type = TAP;
    }

    // decide hold note
    else if(type == HOLD_NOTE) {
        // split into s and t
        char *s, *t;
        char *temp = strchr(tok, '~');
        *temp = '\0';
        s = tok, t = temp+1;

        int dur = get_dur(t, chart, time, delta, labels, f);

        k = decide(s, decisions, chart, time, dur, &info, f);

        if(k == -1) {
            return;
        }

        parser_assert(f, 0 <= k && k < nk, "key must be number between 0 and %d, received %d\n", nk-1, k);

        chart->lines[i].notes[k].type = HOLD;
        chart->lines[i].notes[k].end = time + dur;
    }

    // invalid
    else {
        parser_error(f, "Invalid note %s\n", tok);
    }


    // set duration, color, and group
    note_t *note = &chart->lines[i].notes[k];
    set_note_clr(chart, note, k);
    set_note_dur(chart, i, k);
    note->group = chart->cur_group;

    // handle truncation adjustments if necessary
    if(info.truncated) {
        handle_truncation(chart, time, note, &info, f);
    }

    // hold duration failsafe
    if(note->type == HOLD && note->end < time) {
        parser_error(f, "hold note has negative duration %d\n", note->end - time);
    }
}

static inline void handle_hueshift(chart_t *chart) {
    chart->hue += chart->hueshift;
    SDL_Color clr = hue2rgb(chart->hue);
    for(int k = 0; k < chart->numkeys; k++) {
        chart->start_clrs[k] = clr;
        chart->hold_clrs[k] = clr;
    }
}

// parse a line of notes at a single timestamp
int parse_notes(chart_t *chart, int i, int time, char *tok, struct dicts *dicts, file_t *f) {
    // record time and read delta
    chart->lines[i].time = time;

    int delta;
    sscanf(tok, "%d", &delta);
    parser_assert(f, delta >= 0, "expected positive note duration, received %d\n", delta);

    delta = convertbpm(chart, delta);

    // feed all remaining tokens to the note parser
    while((tok = strtok(NULL, " \n")) != NULL) {
        parse_note(chart, time, delta, i, tok, dicts, f);

        if(chart->hue_active) {
            handle_hueshift(chart);
        }
    }

    return time + delta;
}

// reads a line from the chart and:
// - if it contains notes, writes them to the chart
// - if it's a command, carries it out
// potentially modifies `line` (uses strtok())
// returns updated timestamp (for the following note, not the current one)
// increments *i if new notes read, leaves it unchanged otherwise
int parse_line(chart_t *chart, int *i, int time, char *line, struct dicts *dicts, file_t *f) {
    char *tok = strtok(line, delim);
    line_type type = get_line_type(tok);

    // a duration followed by 1 or more notes at the current time
    if(type == NOTES) {
        int t = parse_notes(chart, *i, time, tok, dicts, f);
        (*i)++;

        return t;
    }

    // assign a label to the current time
    else if(type == LABEL) {
        parse_label(time, tok, &dicts->labels, f);
        return time;
    }

    // goto a previously defined label
    else if(type == GOTO) {
        return parse_goto(time, &dicts->labels, chart->bpm, f);
    }

    // reset the parser labels, symbols, or scope
    else if(type == RESET) {
        parse_reset(chart, dicts, *i, f);
        return time;
    }

    // set note color(s)
    else if(type == COLOR) {
        parse_color(chart, f);
        return time;
    }

    // set note hues with the option to shift them gradually
    else if(type == HUE) {
        parse_hue(chart, f);
        return time;
    }

    // set clearance(s) when using the underscore feature
    else if(type == CLEARANCE) {
        parse_clearance(chart, f);
        return time;
    }

    // set truncation parameters
    else if(type == TRUNCATE) {
        parse_truncate(chart, f);
        return time;
    }

    // assign a group to the following notes
    else if(type == GROUP) {
        parse_group(chart, f);
        return time;
    }

    else if(type == HOLDTARGET) {
        parse_holdtarget(chart, &dicts->labels, f);
        return time;
    }

    else if(type == BLENDMODE) {
        parse_blendmode(chart, f);
        return time;
    }

    // set the global bpm
    else if(type == BPM) {
        parse_bpm(chart, f );
        return time;
    }

    // temporarily change the bpm
    else if(type == TEMPBPM) {
        parse_tempbpm(chart, f);
        return time;
    }

    // print the current chart time to the console/log
    else if(type == TIME) {
        parser_log(f, "current time is %d\n", time);
        return time;
    }

    // instruct the engine to end the chart at the current time
    else if(type == END) {
        chart->end_time = time;
        return time;
    }

    // INVALID
    else {
        parser_error(f, "Invalid token \"%s\" with type %d\n", tok, type);
        return -1; // never runs
    }

}

