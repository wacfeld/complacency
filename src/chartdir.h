#ifndef CHARTDIR_H
#define CHARTDIR_H

#include <stdbool.h>

typedef struct conf conf_t;

#define MAX_PATH_LEN 1024 // maximum path length
#define MAX_CHARTS 10 // max charts per chart directory
#define MAX_CHARTDIRS 50 // max chart directories
#define INFO_MAX 1024

typedef struct {
    // what does the GUI call the song/chart collection?
    char name[MAX_PATH_LEN];

    // full path (relative to working directory) to the WAV file
    char audio[MAX_PATH_LEN];

    // full paths to the chart files, ordered alphabetically
    char charts[MAX_CHARTS][MAX_PATH_LEN];
    int num_charts;

    char info[INFO_MAX+1];
} chart_dir;

int get_all_charts(char *path, chart_dir *cds, int max);
bool read_chart_dir(char *path, chart_dir *cd);
void populate_songlist(chart_dir *cds, int num, conf_t *conf);
void populate_chartlist(chart_dir *cd, conf_t *conf);

void write_chartname(char *dest, const char *chartpath);

#endif
