#include "results.h"
#include "eval.h"
#include "colormap.h"
#include "bmp.h"
#include "log.h"
#include "game.h"

#include <SDL3/SDL.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>

#ifdef __linux__
static const char emulsion_path[] = "emulsion/emulsion";
static const bool ISLINUX = true;
#else
static const char emulsion_path[] = "emulsion/emulsion-windows.exe";
static const bool ISLINUX = false;
#endif

// write to width and height, and return a (dynamically allocated) width * height * 3 bitmap array
unsigned char *eval2bitmap(chart_t *chart, int *width, int *height) {
    int nk = chart->numkeys;
    int w = nk * 2;
    int h = chart->len * 2;

    // allocate, and initialize every pixel as black
    unsigned char (*img)[w][3] = (unsigned char (*)[w][3]) calloc(w * h * 3, 1);
    if(img == NULL) {
        log_msg("eval2bitmap(): couldn't allocate array!\n");
        return NULL;
    }

    for(int i = 0; i < chart->len; i++) {
        note_t *notes = chart->lines[i].notes;
        eval_t *evals = chart->lines[i].eval;

        for(int k = 0; k < nk; k++) {
            if(notes[k].type == NONE) {
                continue;
            }

            SDL_Color clr;
            if(evals[k].state == HIT) {
                int rank = rank_timing(evals[k].timing);
                clr = eval_clr[rank];
            }
            else if(evals[k].state == MISS) {
                clr = eval_clr[FAIL_RANK];
            }
            else { // pending or skipped (in theory it should never be pending)
                clr = pending_clr;
            }

            // write rank color to the left
            img[i*2][k][0] = clr.b;
            img[i*2][k][1] = clr.g;
            img[i*2][k][2] = clr.r;

            // if hold, write hold eval
            if(notes[k].type == HOLD) {
                SDL_Color hold_clr;

                if(evals[k].hold_state == HELD) {
                    hold_clr = clr;
                }
                else if(evals[k].hold_state == HOLD_MISS) {
                    hold_clr = eval_clr[FAIL_RANK];
                } else { // HOLD_PENDING (also theoretically impossible)
                    hold_clr = pending_clr;
                }

                img[i*2+1][k][0] = hold_clr.b;
                img[i*2+1][k][1] = hold_clr.g;
                img[i*2+1][k][2] = hold_clr.r;
            }

            // write timing
            if(evals[k].state == HIT) {
                int timing = evals[k].timing;
                const unsigned char *bgr = colormap[timing + TIMING_MAX];

                img[i*2][nk + k][0] = bgr[0];
                img[i*2][nk + k][1] = bgr[1];
                img[i*2][nk + k][2] = bgr[2];
            }
        }
    }

    // write dimensions and return
    *width = w, *height = h;
    return (unsigned char *) img;
}

// writes to buf a path that looks like [dir]/[chart name]_[timestamp]_[average rank]_[max combo]_[attempt number].bmp
// 0 <= attempt <= 26
// dir must not have a slash at the end
void make_path(char *buf, int max, char *dir, chart_t *chart, struct tm *tm, int attempt) {
    // directory & chart name
    sprintf(buf, "%s/", dir);

    // timestamp
    char *p = buf + strlen(buf);
    strftime(p, max-strlen(buf)-30, "%Y-%m-%d_%H-%M-%S_", tm);

    strcat(buf, chart->song);
    strcat(buf, "_");
    strcat(buf, chart->difficulty);

    // average rank and max combo
    char eval[30];

    char whole[10], frac[10];
    double avg = get_avg_rank(chart->rank_counts);
    score_str(avg, whole, frac);
    int combo = chart->max_combo;

    sprintf(eval, "_%s-%s_%d", whole, frac, combo);
    strcat(buf, eval);

    // attempt number
    if(attempt > 0) {
        p = buf + strlen(buf);
        char s[5];
        sprintf(s, "_%c", 'a' + attempt-1);
        strcat(buf, s);
    }

    // extension
    strcat(buf, ".bmp");
}

void launch_img_viewer(char *imgpath) {
    char command[2*MAX_PATH_LEN + 20];

    if(ISLINUX) {
        sprintf(command, "%s \"%s\" &", emulsion_path, imgpath);
    } else { // windows
        sprintf(command, "start %s \"%s\"", emulsion_path, imgpath);
    }
    int status = system(command);
    if(status != 0) {
        log_msg("could not launch emulsion! command `%s` exited with error code %d\n", command, status);
    }
}

void write_results(game_t *game, chart_t *chart, char *dir) {
    // generate image data
    int width, height;
    unsigned char *img = eval2bitmap(chart, &width, &height);
    if(img == NULL) {
        return;
    }

    // attempt to write file at most 27 times
    time_t rawtime;
    struct tm *tm;
    time(&rawtime);
    tm = localtime(&rawtime);

    char path[MAX_FIELD*2];
    bool success = false;
    for(int attempt = 0; attempt <= 26; attempt++) {
        make_path(path, MAX_FIELD*2, dir, chart, tm, attempt);
        success = write_bitmap(img, height, width, path);
        if(success) {
            break;
        }
    }
    if(success == false) {
        log_msg("Could not save results file!\n");
    } else {
        log_msg("Wrote results to %s!\n", path);
        strcpy(game->results_path, path);
        // launch_img_viewer(emulsion_path, path);
    }
    // TODO dump eval contents to logfile regardless of whether bmp saved

    // free
    free(img);
    img = NULL;
}
