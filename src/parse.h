#ifndef PARSE_H
#define PARSE_H

#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>

#include "chart.h"
#include "log.h"
#include "dict.h"

// dictionaries that the parser uses
struct dicts {
    dict_t labels;
    dict_t decisions;
};

void init_dicts(struct dicts *dicts);
void cleanup_dicts(struct dicts *dicts);

bool line_contains_notes(char *line);
int parse_line(chart_t *chart, int *i, int time, char *line, struct dicts *dicts, file_t *f);

#endif
