// parsing chart commands (GOTO, COLOR, etc.)
#ifndef COMMANDS_H
#define COMMANDS_H

#include <math.h>

#include "dict.h"
#include "log.h"
#include "chart.h"
#include "parse.h"

int convertbpm(chart_t *chart, int time);
int convertbpm(chart_t *chart, int time);

int parse_goto(int time, dict_t *labels, int bpm, file_t *f);
void parse_label(int time, char *tok, dict_t *labels, file_t *f);
void parse_reset(chart_t *chart, struct dicts *dicts, int i, file_t *f);
void parse_truncate(chart_t *chart, file_t *f);
void parse_clearance(chart_t *chart, file_t *f);

void parse_hue(chart_t *chart, file_t *f);
void parse_color(chart_t *chart, file_t *f);
void parse_tempbpm(chart_t *chart, file_t *f);
void parse_bpm(chart_t *chart, file_t *f);

void parse_group(chart_t *chart, file_t *f);

void parse_holdtarget(chart_t *chart, dict_t *labels, file_t *f);
void parse_blendmode(chart_t *chart, file_t *f);

#endif
