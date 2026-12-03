#ifndef CONFIG_H
#define CONFIG_H

#include "chartdir.h"

// chart directories and also the charts inside those directories are selected using the config menu so the max number of options must accomodate this
#define MAX_OPTIONS (MAX_CHARTDIRS > MAX_CHARTS ? MAX_CHARTDIRS : MAX_CHARTS)
#define MAX_OPT_LEN MAX_PATH_LEN

typedef struct conf {
    enum {TIME, NUMBER, LIST} type;
    const char *name;

    // for numbers
    int min, max;
    int amt, shift_amt;

    // for lists
    char options[MAX_OPTIONS][MAX_OPT_LEN];
    char info[MAX_OPTIONS][MAX_OPT_LEN];
    int num_options;

    // if list, contains list index
    int val;
} conf_t;

void write_conf(char *path, conf_t *confs, int num);
bool load_conf(char *path, conf_t *confs, int num);

#endif
