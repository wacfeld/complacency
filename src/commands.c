#include <stdio.h>

#include "commands.h"
#include "lexer.h"
#include "color.h"
#include "util.h"

// check if chart->temp_bpm has been set
// if so, convert the given time from temp bpm to chart bpm
// otherwise return the time unchanged
int convertbpm(chart_t *chart, int time) {
    if(chart->temp_bpm == -1) {
        return time;
    }
    else {
        return time * chart->bpm / chart->temp_bpm;
    }
}

int parse_goto(int time, dict_t *labels, int bpm, file_t *f) {
    char *tok = strtok(NULL, delim);

    if(tok == NULL) {
        parser_error(f, "GOTO expects token\n");
    }

    char *temp;
    if((temp = strtok(NULL, delim)) != NULL) {
        parser_error(f, "GOTO received extra token %s\n", tok);
    }

    // absolute goto
    if(all_digits(tok)) {
        int a;
        sscanf(tok, "%d", &a);
        return a;
    }

    // absolute goto in seconds instead of subdivisions
    else if(tok[0] == '!') {
        double a;
        int c = sscanf(tok+1, "%lf", &a);
        if(c != 1) {
            parser_error(f, "goto (seconds) expected float, received %s\n", tok+1);
        }

        return a * 1000 * bpm / 60;
    }

    // relative goto
    else if((*tok == '+' || *tok == '-') && all_digits(tok+1)) {
        int d;
        sscanf(tok, "%d", &d);
        return time + d;
    }

    else if(isident(tok)) {
        int *ts = (int *) lookup(labels, tok);
        if(ts == NULL) {
            parser_error(f, "could not go to label %s as it is not defined\n", tok);
        }
        return *ts;
    }

    else {
        parser_error(f, "GOTO expected number or identifier, received %s", tok);
    }

    return -1;
}

void parse_label(int time, char *tok, dict_t *labels, file_t *f) {
    char *temp;
    if((temp = strtok(NULL, delim)) != NULL) {
        parser_error(f, "extra token %s after label\n", temp);
    }

    char lab[BUF_LEN];
    sscanf(tok, "%[a-zA-Z0-9_]", lab);

    void *p = lookup(labels, lab);
    if(p != NULL) {
        parser_error(f, "could not create new label '%s': label already exists\n", lab);
    }

    insert(labels, lab, (void *) &time);
}

void parse_reset(chart_t *chart, struct dicts *dicts, int i, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "reset command expects another token\n");
    }

    if(streq(tok, "labels")) {
        dicts->labels.len = 0;
    }
    else if(streq(tok, "symbols")) {
        dicts->decisions.len = 0;
    }
    else if(streq(tok, "scope")) {
        chart->scope_ind = i;
    }
    else {
        parser_error(f, "reset command received invalid token '%s'\n", tok);
    }
}


// "truncate gap ..." -> how large of a gap to leave
// "truncate dur ..." -> how duration of the resulting note is determined
// "truncate color ..." -> how color of the resulting note is determined
// "truncate group ..." -> what group(s) can truncation target?
void parse_truncate(chart_t *chart, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "truncate command expects another token\n");
    }

    if(streq(tok, "gap")) {
        tok = strtok(NULL, delim);
        if(tok == NULL) {
            parser_error(f, "truncate gap command expects another token\n");
        }

        int tr;
        sscanf(tok, "%d", &tr);
        if(tr < 0) {
            parser_error(f, "expected non-negative truncate amount, received %s\n", tr);
        }

        tr = convertbpm(chart, tr);
        chart->truncate_gap = tr;
    }

    else if(streq(tok, "dur")) {
        tok = strtok(NULL, delim);
        if(tok == NULL) {
            parser_error(f, "truncate dur command expects another token\n");
        }

        if(streq(tok, "new")) {
            chart->truncate_dur = DUR_NEW;
        } else if(streq(tok, "old")) {
            chart->truncate_dur = DUR_OLD;
        } else if(streq(tok, "longer")) {
            chart->truncate_dur = DUR_LONGER;
        } else if(streq(tok, "shorter")) {
            chart->truncate_dur = DUR_SHORTER;
        }
        else {
            parser_error(f, "truncate dur received invalid value \"%s\"\n", tok);
        }
    }

    else if(streq(tok, "color")) {
        tok = strtok(NULL, delim);
        if(tok == NULL) {
            parser_error(f, "truncate color command expects another token\n");
        }

        if(streq(tok, "new")) {
            chart->truncate_clr = CLR_NEW;
        } else if(streq(tok, "old")) {
            chart->truncate_clr = CLR_OLD;
        } else if(streq(tok, "mix")) {
            chart->truncate_clr = CLR_MIX;
        } else if(streq(tok, "blend")) {
            chart->truncate_clr = CLR_BLEND;
        } else if(streq(tok, "blendbody")) {
            chart->truncate_clr = CLR_BLEND_BODY;
        } else if(streq(tok, "blendstart")) {
            chart->truncate_clr = CLR_BLEND_START;
        }
        else {
            parser_error(f, "truncate color received invalid value \"%s\"\n", tok);
        }
    }

    else if(streq(tok, "group")) {
        tok = strtok(NULL, delim);
        if(tok == NULL) {
            parser_error(f, "truncate group command expects another token\n");
        }

        if(streq(tok, "any")) {
            chart->truncate_group = -1;
        }

        else {
            int g = -1;
            sscanf(tok, "%d", &g);
            if(g < 0) {
                parser_error(f, "truncate group must be \"any\" or non-negative integer, received \"%s\"\n", tok);
            }
            chart->truncate_group = g;
        }
    }

    else {
        parser_error(f, "truncate command received invalid token '%s'\n", tok);
    }
}

void parse_clearance(chart_t *chart, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "clearance command expects another token\n");
    }

    // if prefix ('+', '-', or '~') is present, only set the clearances that that prefix covers
    bool forward=true, backward=true, backwardhold=true;
    if(*tok == '+') {
        backward = backwardhold = false;
        tok++;
    }
    else if(*tok == '-') {
        forward = false;
        tok++;
    }
    else if(*tok == '~') {
        forward = backward = false;
        tok++;
    }

    if(!all_digits(tok)) {
        parser_error(f, "expected number for clearance, received %s\n", tok);
    }
    int cl;
    sscanf(tok, "%d", &cl);
    if(cl < 0) {
        parser_error(f, "expected non-negative clearance, received %s\n", cl);
    }

    cl = convertbpm(chart, cl);

    if(forward) chart->forward_clearance = cl;
    if(backward) chart->backward_clearance = cl;
    if(backwardhold) chart->backward_hold_clearance = cl;
}

void parse_hue(chart_t *chart, file_t *f) {
    char *tok1 = strtok(NULL, delim);
    if(tok1 == NULL) {
        parser_error(f, "hue command expects 1 or 2 tokens\n");
    }

    if(streq(tok1, "print")) {
        SDL_Color clr = hue2rgb(chart->hue);
        parser_log(f, "hue is %f a.k.a. 0x%02x%02x%02x, amt is %f\n", chart->hue, clr.r, clr.g, clr.b, chart->hueshift);
        return;
    }

    char *tok2 = strtok(NULL, delim);
    if(tok2 == NULL) {
        parser_error(f, "hue command expects another token\n");
    }

    float h, s;
    bool relative = false;
    if(!streq(tok1, "-")) {
        if(*tok1 == '+') {
            relative = true;
            tok1++;
        }
        sscanf(tok1, "%f", &h);
        if(relative) {
            chart->hue += h;
        } else {
            chart->hue = h;
        }
    }

    if(!streq(tok2, "-")) {
        sscanf(tok2, "%f", &s);
        chart->hueshift = s;
    }

    SDL_Color clr = hue2rgb(chart->hue);
    for(int k = 0; k < chart->numkeys; k++) {
        chart->start_clrs[k] = clr;
        chart->hold_clrs[k] = clr;
    }

    chart->hue_active = true;
    chart->disco_start = false;
    chart->disco_hold = false;
}

void parse_color(chart_t *chart, file_t *f) {
    chart->hue_active = false;

    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "color command expects another token\n");
    }

    // see if start or hold specified (default to both)
    bool start = true, hold = true;
    if(streq(tok, "start")) {
        hold = false;
        tok = strtok(NULL, delim);
    }
    else if(streq(tok, "hold")) {
        start = false;
        tok = strtok(NULL, delim);
    }

    // instruct the parser to pick a new random color for each note until further note
    if(streq(tok, "disco")) {
        // accept an optional brightness value
        tok = strtok(NULL, delim);
        if(tok != NULL) {
            int brightness;
            sscanf(tok, "%x", &brightness);

            parser_assert(f, 0 <= brightness && brightness <= 255, "disco brightness must be between 0x0 and 0xFF, received 0x%x\n", brightness);
            chart->disco_brightness = brightness;
        } else {
            chart->disco_brightness = 255;
        }

        chart->disco_start = start;
        chart->disco_hold = hold;
        return;
    } else {
        chart->disco_start = false;
        chart->disco_hold = false;
    }

    // set a random color
    if(streq(tok, "random")) {
        SDL_Color clr = random_color();
        for(int i = 0; i < chart->numkeys; i++) {
            if(start) chart->start_clrs[i] = clr;
            if(hold) chart->hold_clrs[i] = clr;
        }
        return;
    }

    // assign each lane its own color
    if(streq(tok, "lanes")) {
        for(int k = 0; k < chart->numkeys; k++) {
            tok = strtok(NULL, delim);
            if(tok == NULL) {
                parser_error(f, "color lanes expects %d colors, received %d\n", chart->numkeys, k);
            }
            if(start) chart->start_clrs[k] = hex2clr(tok, f);
            if(hold) chart->hold_clrs[k] = hex2clr(tok, f);
        }
    }

    else {
        SDL_Color clr = hex2clr(tok, f);
        for(int i = 0; i < chart->numkeys; i++) {
            if(start) chart->start_clrs[i] = clr;
            if(hold) chart->hold_clrs[i] = clr;
        }
    }

    // accept an optional hex brightness (not the same as alpha but has a similar effect against a black background)
    tok = strtok(NULL, delim);
    if(tok != NULL) {
        int brightness;
        sscanf(tok, "%x", &brightness);
        parser_assert(f, 0 <= brightness && brightness <= 255, "brightness must be between 0x0 and 0xFF, received 0x%x\n", brightness);

        for(int k = 0; k < chart->numkeys; k++) {
            if(start) chart->start_clrs[k] = adjust_brightness(chart->start_clrs[k], brightness);
            if(hold) chart->hold_clrs[k] = adjust_brightness(chart->hold_clrs[k], brightness);
        }
    }
}

void parse_blendmode(chart_t *chart, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "blendmode command expects another token\n");
    }

    if(streq(tok, "hsv")) {
        chart->blendhsv = true;
    } else if(streq(tok, "rgb")) {
        chart->blendhsv = false;
    } else {
        parser_error(f, "blendmode received invalid mode \"%s\"\n", tok);
    }
}

void parse_holdtarget(chart_t *chart, dict_t *labels, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "holdtarget command expects another token\n");
    }

    // no hold target
    if(streq(tok, "-")) {
        chart->holdtarget = -1;
    }

    // label
    else if(isident(tok)) {
        int *ts = (int *) lookup(labels, tok);
        if(ts == NULL) {
            parser_error(f, "holdtarget received undefined label \"%s\"\n", tok);
        }
        chart->holdtarget = *ts;
        chart->holdtarget_absolute = true;
    }

    // numerical time
    else {
        bool absolute = true;
        char *s = tok;
        if(*s == '+') {
            absolute = false;
            s++;
        }

        if(!all_digits(s)) {
            parser_error(f, "holdtarget expected non-negative integer, received \"%s\"\n", tok);
        }

        int holdtarget = -1;
        sscanf(s, "%d", &holdtarget);
        chart->holdtarget = holdtarget;
        chart->holdtarget_absolute = absolute;
    }
}

void parse_bpm(chart_t *chart, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "bpm command expects another token\n");
    }

    double bpm = -1;
    sscanf(tok, "%lf", &bpm);
    if(bpm <= 0) {
        parser_error(f, "bpm command expected positive number, received \"%s\"\n", tok);
    }
    chart->bpm = bpm;
}

void parse_tempbpm(chart_t *chart, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "tempbpm command expects another token\n");
    }

    if(streq(tok, "default")) {
        chart->temp_bpm = -1;
        return;
    }

    double bpm = -1;
    sscanf(tok, "%lf", &bpm);
    if(bpm <= 0) {
        parser_error(f, "expected positive bpm, received %s\n", tok);
    }

    chart->temp_bpm = bpm;
}

void parse_group(chart_t *chart, file_t *f) {
    char *tok = strtok(NULL, delim);
    if(tok == NULL) {
        parser_error(f, "group command expects a number\n", tok);
    }

    int g = -1;
    sscanf(tok, "%d", &g);
    if(g < 0) {
        parser_error(f, "group must be non-negative integer, received \"%s\"\n", tok);
    }
    chart->cur_group = g;
}
