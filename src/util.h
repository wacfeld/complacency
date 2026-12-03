#ifndef UTIL_H
#define UTIL_H

#include <ctype.h>
#include <string.h>
#include <math.h>
#include <stdbool.h>

static inline void capitalize(char *s) {
    while(*s) {
        if(islower(*s)) {
            *s += 'A'-'a';
        }

        s++;
    }
}

static inline int min(int a, int b) {
    if(a < b) return a;
    return b;
}

static inline int max(int a, int b) {
    if(a > b) return a;
    return b;
}

static inline double fmin3(double a, double b, double c) {
    return fmin(fmin(a, b), c);
}

static inline double fmax3(double a, double b, double c) {
    return fmax(fmax(a, b), c);
}

static inline bool streq(const char *s, const char *t) {
    return strcmp(s, t) == 0;
}

#endif
