#ifndef RESULTS_H
#define RESULTS_H

#include "chart.h"
#include "game.h"

void write_results(game_t *game, chart_t *chart, char *dir);
void launch_img_viewer(char *imgpath);

#endif
