#include <ctype.h>

#include "util.h"
#include "parse.h"
#include "decide.h"
#include "chart.h"
#include "lexer.h"

#define MAX_SYM 10
#define SYM_LEN 20

static const char alpha_underscore[] = "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ_";
static const char numeric[] = "0123456789";

// is the given character a start-of-note modifier?
static inline bool is_modifier(char c) {
    return c == '^' || c == '&';
}

// returns length of symbol (including sign)
// returns 0 if no symbol read
// writes symbol name (including sign) to s 
int next_symbol(const char *str, char s[SYM_LEN], file_t *f) {
    parser_assert(f, *str == '+' || *str == '-', "next_symbol(): *s must be + or minus, received '%c'\n", *s);

    int c = strspn(str+1, alpha_underscore);
    if(c == 0) {
        parser_error(f, "expected symbol name after sign in %s\n", str);
    }
    if(c+1 >= SYM_LEN) {
        parser_error(f, "max symbol length is %d (token is %s)\n", SYM_LEN-1, str);
    }

    memcpy(s, str, c+1);
    s[c+1] = '\0';
    return c+1;
}

// figure out which keys are candidates for the current note
// returns number of characters read (NOT number of keys extracted)
// writes number of keys extracted into n
int extract_candidates(const char *str, int cand[MAX_KEYS], int *num_cand, int numkeys, file_t *f) {
    if(*str == '*') {
        for(int i = 0; i < numkeys; i++) {
            cand[i] = i;
        }
        *num_cand = numkeys;
        return 1;
    }

    else {
        int c = strspn(str, numeric);
        parser_assert(f, c > 0, "expected keys after prefix, received %s\n", str);
        parser_assert(f, c <= MAX_KEYS, "expected at most %d keys, received %s\n", numkeys, str);
        
        for(int i = 0; i < c; i++) {
            cand[i] = str[i] - '0';
            parser_assert(f, 0 <= cand[i] && cand[i] < numkeys, "key must be between %d and %d, received %d\n", 0, numkeys-1, cand[i]);
        }
        *num_cand = c;
        return c;
    }
}

// given a note ([0 or more prefixes] + [1 or more candidates] + [0 or more suffixes]), break it down into its constituent parts
void decompose(const char *input, int cand[MAX_KEYS], int *num_cand, char pre[MAX_SYM][SYM_LEN], int *num_pre, char suff[MAX_SYM][SYM_LEN], int *num_suff, int numkeys, file_t *f) {
    const char *str = input;

    // extract prefixes
    int i = 0;
    while(*str == '+' || *str == '-') {
        if(i >= MAX_SYM) {
            parser_error(f, "maximum number of prefixes is %d (%s)\n", MAX_SYM, input);
        }

        int c = next_symbol(str, pre[i], f);
        str += c;

        i++;
    }
    *num_pre = i;

    // extract candidates
    {
        int c = extract_candidates(str, cand, num_cand, numkeys, f);
        str += c;
    }

    // extract suffixes
    i = 0;
    while(*str == '+' || *str == '-') {
        if(i >= MAX_SYM) {
            parser_error(f, "maximum number of prefixes is %d (%s)\n", MAX_SYM, input);
        }

        int c = next_symbol(str, suff[i], f);
        str += c;

        i++;
    }
    *num_suff = i;

    if(*str != '\0') {
        parser_error(f, "encountered extra characters after suffix '%s'\n", str);
    }
}

// do intervals [a,b] and [x,y] have a non-empty intersection?
bool intervals_intersect(int a, int b, int x, int y) {
    return (a <= x && x <= b) || (x <= a && a <= y);
}

// go through chart and find hold notes that overlap with the new note
// truncate them and write the remaining duration to the provided pointer (if not NULL)
// (this relies on there being at most one overlapping note)
void truncate(chart_t *chart, int time, int dur, int k, truncate_t *info) {
    info->truncated = false;

    int gap = chart->truncate_gap;

    for(int i = chart->scope_ind; i < chart->len+1; i++) {
        note_t *note = &chart->lines[i].notes[k];

        if(note->type == HOLD) {
            int hold_start = chart->lines[i].time;
            int hold_end = note->end;

            if(hold_start < time && time <= hold_end) {
                int offset = time - hold_start;

                // new note is very close to start of hold; convert hold to tap
                if(gap >= offset) {
                    note->type = TAP;
                    note->end = 0;
                }
                else {
                    note->end = time - gap;
                }

                info->truncated = true;
                info->end = hold_end;
                info->clr = note->hold_clr;
            }
        }
    }
}

// determine if a note's group matches the target group
static inline bool groups_match(int target_group, int note_group) {
    if(target_group == -1) { // -1 means any group
        return true;
    }
    return target_group == note_group;
}

// go through chart and check for any tap notes or active hold notes at the current time
// and mark their keys as invalid
void handle_underscore(chart_t *chart, int time, int dur, bool trunc, int cand[MAX_KEYS], int num_cand, bool valid[MAX_KEYS]) {
    int fore = chart->forward_clearance;
    int back = chart->backward_clearance;
    int backhold = chart->backward_hold_clearance;

    int a; // set based on whether the other note is a hold or tap
    int b = time + dur + fore;

    for(int c = 0; c < num_cand; c++) {
        int k = cand[c];

        for(int i = chart->scope_ind; i < chart->len+1; i++) {
            int x = chart->lines[i].time;
            int y;

            note_t *note = &chart->lines[i].notes[k];

            if(note->type == TAP) {
                y = x;
                a = time - back;
            }

            else if(note->type == HOLD) {
                // if trunc is true, treat the hold note as if it were a tap note
                if(trunc && groups_match(chart->truncate_group, note->group)) {
                    y = x;
                    a = time - back;
                } else {
                    y = note->end;
                    a = time - backhold;
                }
            }

            else {
                continue;
            }

            if(intervals_intersect(a, b, x, y)) {
                valid[c] = false;
                break;
            }
        }
    }
}

// lookup given symbol and ban/override based on what it contains
void handle_sym(const char *str, int cand[MAX_KEYS], int num_cand, bool valid[MAX_KEYS], dict_t *decisions, chart_t *chart, int time, int dur, bool trunc, file_t *f) {
    bool pos = (*str == '+');
    const char *sym = str+1;

    if(streq(sym, "_")) {
        parser_assert(f, pos == false, "+_ not supported, only -_ is supported\n");
        handle_underscore(chart, time, dur, trunc, cand, num_cand, valid);
    }

    decision_t *dec = (decision_t *) lookup(decisions, sym);
    // if symbol doesn't exist ignore it for now
    if(dec == NULL) {
        return;
    }

    // ban everything but the selected index
    if(pos) {
        for(int i = 0; i < num_cand; i++) {
            if(i != dec->ind) {
                valid[i] = false;
            }
        }
    }

    // ban everything in occupied[]
    else {
        for(int i = 0; i < num_cand; i++) {
            int k = cand[i];
            if(dec->occupied[k]) {
                valid[i] = false;
            }
        }
    }
}

// d is an INDEX
// k is a KEY
void update_prefix(const char *str, int d, int k, dict_t *decisions) {
    // prefix doesn't update for negatives
    if(*str == '-') {
        return;
    }

    const char *sym = str+1;
    if(streq(sym, "_")) {
        return;
    }
    decision_t *dec = (decision_t *) lookup(decisions, sym);

    if(dec == NULL) {
        decision_t new_dec = {.ind = d};
        for(int i = 0; i < MAX_KEYS; i++) {
            new_dec.occupied[i] = (i == k);
        }

        insert(decisions, sym, &new_dec);
    }

    else {
        dec->occupied[k] = true;
    }
}

// d is an INDEX
// k is a KEY
void update_suffix(const char *str, int d, int k, dict_t *decisions) {
    const char *sym = str+1;
    if(streq(sym, "_")) {
        return;
    }
    decision_t *dec = (decision_t *) lookup(decisions, sym);

    if(dec == NULL) {
        decision_t new_dec = {.ind = d};
        for(int i = 0; i < MAX_KEYS; i++) {
            new_dec.occupied[i] = (i == k);
        }

        insert(decisions, sym, &new_dec);
    }

    else {
        dec->ind = d;
        for(int i = 0; i < MAX_KEYS; i++) {
            dec->occupied[i] = (i == k);
        }
    }
}

// given a note (modifiers + prefixes + candidates + suffixes) and a non-negative duration, decide what key it should be assigned to
// also handle possible truncation
// returns -1 if cannot decide
int decide(char *str, dict_t *decisions, chart_t *chart, int time, int dur, truncate_t *trunc_info, file_t *f) {
    if(*str == 0) {
        parser_error(f, "key indicator empty\n");
    }

    // if random == true, randomly select a valid candidate from the list
    // if random == false, select the first valid candidate from the list
    bool random = true;

    // if trunc == true, handle_underscore() will allow notes to be placed inside hold notes, truncating them
    // if trunc == false, the entire duration of the hold note is off limits to handle_underscore()
    bool trunc = false;

    while(is_modifier(*str)) {
        if(*str == '^') {
            random = false;
        }
        if(*str == '&') {
            trunc = true;
        }

        str++;
    }

    // break into parts
    char prefixes[MAX_SYM][SYM_LEN], suffixes[MAX_SYM][SYM_LEN];
    int candidates[MAX_KEYS];
    int num_pre, num_suff, num_cand;

    decompose(str, candidates, &num_cand, prefixes, &num_pre, suffixes, &num_suff, chart->numkeys, f);

    bool valid[MAX_KEYS];
    for(int i = 0; i < num_cand; i++) {
        valid[i] = true;
    }

    for(int i = 0; i < num_pre; i++) {
        handle_sym(prefixes[i], candidates, num_cand, valid, decisions, chart, time, dur, trunc, f);
    }
    for(int i = 0; i < num_suff; i++) {
        handle_sym(suffixes[i], candidates, num_cand, valid, decisions, chart, time, dur, trunc, f);
    }

    // put the not-banned candidates into an array
    int final[MAX_KEYS];
    int num_final = 0;
    for(int i = 0; i < num_cand; i++) {
        if(valid[i]) {
            final[num_final] = candidates[i];
            num_final++;
        }
    }
    if(num_final == 0) {
        parser_warn(f, "could not decide for string %s\n", str);
        return -1;
    }

    // random select
    int r;
    if(random) {
        r = rand() % num_final;
    } else {
        r = 0;
    }
    // find original index
    int d = -1;
    do {
        d++;
    } while(candidates[d] != final[r]);

    // get the selected key
    int k = candidates[d];

    // truncate
    if(trunc) {
        truncate(chart, time, dur, k, trunc_info);
    }

    // update symbols
    for(int i = 0; i < num_pre; i++) {
        update_prefix(prefixes[i], d, k, decisions);
    }
    for(int i = 0; i < num_suff; i++) {
        update_suffix(suffixes[i], d, k, decisions);
    }

    return k;
}

