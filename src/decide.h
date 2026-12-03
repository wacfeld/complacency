#ifndef DECIDE_H
#define DECIDE_H

#include <SDL3/SDL.h>

#include "chart.h"
#include "dict.h"
#include "log.h"
#include "decide.h"

typedef struct {
    int ind;
    bool occupied[MAX_KEYS];
} decision_t;

// store the end time and hold-color of the truncated note
typedef struct {
    bool truncated;
    int end;
    SDL_Color clr;
} truncate_t;

int decide(char *str, dict_t *decisions, chart_t *chart, int time, int dur, truncate_t *trunc_info, file_t *f);

#endif
