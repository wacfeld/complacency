#include <string.h>
#include <stdio.h>
#include <SDL3/SDL.h>
#include <stdlib.h>

#include "config.h"
#include "log.h"
#include "lexer.h"
#include "version.h"

static const char preamble[] =
    "# This file is automatically written to when the program exits normally\n"
    "# It remembers your settings between sessions\n"
    "# To restore default settings, delete this file\n"
;

bool load_conf(char *path, conf_t *confs, int num) {
    FILE *fp = fopen(path, "r");
    if(fp == NULL) {
        log_msg("Settings file %s does not exist -- loading defaults\n", path);
        return false;
    }

    // read into temp array first, then if all succeeded copy over
    int *temp = malloc(sizeof(int) * num);
    if(!temp) {
        log_msg("load_conf(): malloc failed!\n");
        return false;
    }

    file_t f = {.name=path, .line=0};
    if(setjmp(f.jumpbuf)) { // if any errors occur during parsing we jump back to here
        fclose(fp);
        fp = NULL;
        log_msg("Error occurred while loading settings! Reverting to defaults\n");
        return false;
    }

    char buf[BUF_LEN];
    for(int i = 0; i < num; i++) {
        if(readline(buf, BUF_LEN, fp, &f) == false) {
            parser_error(&f, "expected %d settings, only received %d\n", num, i);
        }

        int d;
        int c = sscanf(buf, "%d", &d);
        if(c != 1) {
            parser_error(&f, "expected integer, received %s\n", buf);
        }

        temp[i] = d;
    }

    fclose(fp);
    fp = NULL;

    // copy over and cap
    for(int i = 0; i < num; i++) {
        confs[i].val = temp[i];

        if(confs[i].type == LIST) {
            if(confs[i].val < 0) confs[i].val = 0;
            if(confs[i].val >= confs[i].num_options) confs[i].val = confs[i].num_options - 1;
        }
        else {
            if(confs[i].val > confs[i].max) confs[i].val = confs[i].max;
            if(confs[i].val < confs[i].min) confs[i].val = confs[i].min;
        }
    }

    free(temp);
    temp = NULL;
    return true;
}

void write_conf(char *path, conf_t *confs, int num) {
    FILE *fp = fopen(path, "w");
    if(fp == NULL) {
        log_msg("could not open file %s for writing!\n", path);
        return;
    }

    fprintf(fp, "# complacency version %s\n", version_string);
    fprintf(fp, preamble);

    for(int i = 0; i < num; i++) {
        fprintf(fp, "%d\n", confs[i].val);
    }

    fclose(fp);
    fp = NULL;
}
