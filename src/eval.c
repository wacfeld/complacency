#include "eval.h"
#include "config.h"

#include <stdlib.h>
#include <stdio.h>
#include <math.h>
#include <limits.h>

// negative -> early
// positive -> late
// +/- 35 -> S
// +/- 70 -> A
// +/- 105 -> B
// +/- 140 -> C
// greater than 140 -> F
const int windows[NUM_RANKS] = {35, 70, 105, 140, 175};
const int num_windows = NUM_RANKS; // just an alias

const char eval_letter[] = {'S', 'A', 'B', 'C', 'F'};

static const int NO_TIMING = INT_MAX;

const SDL_Color eval_clr[] = {
    {.r=255, .g=215, .b=0,   .a=255}, // S -> gold
    {.r=255, .g=165, .b=0,   .a=255}, // A -> orange
    {.r=0,   .g=255, .b=0,   .a=255}, // B -> green
    {.r=0,   .g=255, .b=255, .a=255}, // C -> turquoise
    {.r=255, .g=0,   .b=0,   .a=255}, // F -> red
};
const SDL_Color pending_clr = {.r=255, .g=255, .b=255, .a=128};  // pending -> gray

// the window in which a press is considered to belong to a certain note (includes misses)
const int capture_window = windows[num_windows-1];
const int hold_leniency_window = windows[num_windows-2];

// find index of most recently evaluated note for given key
// returns -1 if none exist
int get_latest_eval_ind(game_t *game, int k) {
    chart_t *chart = game->chart;

    // find index of earliest pending-evaluation note
    int ind = chart->eval_ind;
    while(ind < chart->len) {
        if(chart->lines[ind].notes[k].type != NONE && chart->lines[ind].eval[k].state == PENDING) {
            break;
        }
        ind++;
    }
    ind--;
    
    // then go backwards and search for the latest evaluated note
    while(ind >= 0) {
        if(chart->lines[ind].notes[k].type != NONE) {
            if(chart->lines[ind].eval[k].state == HIT || chart->lines[ind].eval[k].state == MISS) {
                break;
            }
        }
        ind--;
    }
    return ind;
}

// a single consistent way of formatting the numerical score
void score_str(double avg_rank, char *whole_str, char *frac_str) {
    double frac, whole;
    frac = modf(avg_rank, &whole);

    // calculating the fractional part this way ensures no rounding up
    // this way tens of thousands of S ranks with one A rank will still result in a score of 3.9999 instead of 4.0000
    int int_frac = frac * 10000, int_whole = whole;

    sprintf(whole_str, "%d", int_whole);
    sprintf(frac_str, "%04d", int_frac);
}

double get_avg_rank(int *rank_counts) {
    int num_ranks = 0;
    int sum_ranks = 0;

    for(int i = 0; i < NUM_RANKS; i++) {
        num_ranks += rank_counts[i];
        sum_ranks += rank_counts[i] * (NUM_RANKS - 1 - i);
    }

    if(num_ranks == 0) {
        return 0;
    } else {
        return (double) sum_ranks / num_ranks;
    }
}

int rank_timing(int ms) {
    ms = abs(ms);
    for(int i = 0; i < num_windows; i++) {
        if(ms <= windows[i]) {
            return i;
        }
    }
    return num_windows-1;
}

static inline int div2ms(int div, int bpm) {
    return div * 60 / bpm;
}

// t and now are in subdivisions
// latency is in ms
// (after accounting for latency) if t is before now, the result will be negative
static inline int ms_until(int t, int now, int latency, int bpm) {
    return div2ms(t - now, bpm) + latency;
}

// update combo and rank counts upon making an evaluation
void update_stats(chart_t *chart, int rank, int timing) {
    chart->last_eval = rank;
    chart->rank_counts[rank]++;

    // fail
    if(rank == FAIL_RANK) {
        chart->combo = 0;
    }

    // not fail
    else {
        chart->combo++;
        if(chart->max_combo < chart->combo) {
            chart->max_combo = chart->combo;
        }
    }

    // early/late
    if(timing != NO_TIMING) {
        if(timing < 0) {
            chart->early_counts[rank]++;
        }
        else if(timing > 0) {
            chart->late_counts[rank]++;
        }

        // use Welford's algorithm to compute a running mean and variance without need for a second pass
        // https://en.wikipedia.org/wiki/Algorithms_for_calculating_variance#Welford's_online_algorithm
        chart->timing_count++;
        double old_mean = chart->timing_mean;
        chart->timing_mean += (timing - chart->timing_mean) / chart->timing_count;
        chart->timing_m2 += (timing - old_mean) * (timing - chart->timing_mean);
    }
}

// increment eval_ind until back in the capture window, marking all still-pending notes as misses
void update_eval_ind(game_t *game) {
    chart_t *chart = game->chart;

    int now = chart->cur_time;
    conf_t *lat_conf = &game->config[CONF_LATENCY];
    int lat = lat_conf->val;
    int bpm = chart->bpm;
    int numkeys = chart->numkeys;

    int ind = chart->eval_ind;
    while(ind < chart->len && ms_until(chart->lines[ind].time, now, lat, bpm) < -capture_window) {
        for(int k = 0; k < numkeys; k++) {
            if(chart->lines[ind].notes[k].type != NONE && chart->lines[ind].eval[k].state == PENDING) {
                // note has left the capture window, mark as a miss
                chart->lines[ind].eval[k].state = MISS;
                chart->lines[ind].eval[k].rank = FAIL_RANK;
                chart->lines[ind].eval[k].timing = NO_TIMING;
                if(chart->lines[ind].notes[k].type == HOLD) {
                    chart->lines[ind].eval[k].hold_state = HOLD_MISS;
                }

                // award two failed judgments
                update_stats(chart, FAIL_RANK, NO_TIMING);
                update_stats(chart, FAIL_RANK, NO_TIMING);
            }
        }
        ind++;
    }
    chart->eval_ind = ind;
}

// check for active holds and evaluate them
void eval_active_holds(game_t *game) {
    chart_t *chart = game->chart;
    int numkeys = chart->numkeys;

    int now = chart->cur_time;
    conf_t *lat_conf = &game->config[CONF_LATENCY];
    int lat = lat_conf->val;
    int bpm = chart->bpm;

    for(int k = 0; k < numkeys; k++) {
        int t = chart->hold_to[k];
        int ind = chart->hold_ind[k];

        // skip of no active hold
        if(t == -1) {
            continue;
        }

        // hold is over, mark as success and deactivate
        if(ms_until(t, now, lat, bpm) < 0) {
            chart->lines[ind].eval[k].hold_state = HELD;

            // award the same rank as the beginning of the hold
            update_stats(chart, chart->lines[ind].eval[k].rank, NO_TIMING);

            chart->hold_to[k] = -1;
            chart->hold_ind[k] = -1;
        }

        // hold is not over but key has been released
        else if(game->lanes[k] == OFF) {
            // if released within this window, be lenient and still mark as success
            if(ms_until(t, now, lat, bpm) < hold_leniency_window) {
                chart->lines[ind].eval[k].hold_state = HELD;
                // award the same rank as the beginning of the hold
                update_stats(chart, chart->lines[ind].eval[k].rank, NO_TIMING);
            }

            // otherwise mark as miss
            else {
                chart->lines[ind].eval[k].hold_state = HOLD_MISS;
                update_stats(chart, FAIL_RANK, NO_TIMING);
            }

            // deactivate
            chart->hold_to[k] = -1;
            chart->hold_ind[k] = -1;
        }
    }
}

void eval_presses(game_t *game) {
    chart_t *chart = game->chart;
    int numkeys = chart->numkeys;

    int now = chart->cur_time;
    conf_t *lat_conf = &game->config[CONF_LATENCY];
    int lat = lat_conf->val;
    int bpm = chart->bpm;

    // iterate through all just-pressed keys
    for(int k = 0; k < numkeys; k++) {
        if(game->lanes[k] != PRESS) {
            continue;
        }

        // look for the earliest pending-evaluation note inside the capture window
        int i = chart->eval_ind;
        while(i < chart->len) {
            // if we've left the capture window, quit
            if(ms_until(chart->lines[i].time, now, lat, bpm) > capture_window) {
                i = -1;
                break;
            }

            if(chart->lines[i].notes[k].type != NONE && chart->lines[i].eval[k].state == PENDING) {
                break;
            }

            i++;
        }

        if(i >= chart->len) {
            i = -1;
        }

        // if no eligible note, skip
        if(i == -1) {
            continue;
        }

        // calculate timing
        int d = -ms_until(chart->lines[i].time, now, lat, bpm); // negate the value so that early -> negative, late -> positive

        // evaluate and rank
        chart->lines[i].eval[k].state = HIT;
        chart->lines[i].eval[k].timing = d;

        int rank = rank_timing(d);
        chart->lines[i].eval[k].rank = rank;
        update_stats(chart, rank, d);

        // if tap note, award the same judgment again (but remove the timing)
        if(chart->lines[i].notes[k].type == TAP) {
            update_stats(chart, rank, NO_TIMING);
        }

        // if hold note, do other stuff
        else if(chart->lines[i].notes[k].type == HOLD) {
            // initial timing was failed, award a second fail
            if(rank == FAIL_RANK) {
                chart->lines[i].eval[k].hold_state = HOLD_MISS;
                update_stats(chart, FAIL_RANK, NO_TIMING);
            }

            // activate hold otherwise
            else {
                chart->hold_to[k] = chart->lines[i].notes[k].end;
                chart->hold_ind[k] = i;
            }
        }
    }
}

// NOTE: this function is improperly implemented for looping charts
// fixing this would be a pain so instead we just require that charts have ~1 second of silence at the beginning and end
// the looping is only necessary for the intro anyways
void evaluate(game_t *game) {
    eval_active_holds(game);
    update_eval_ind(game);
    eval_presses(game);
}

