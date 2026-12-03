#ifndef COLOR_H
#define COLOR_H

#include "log.h"

struct hsv {
    // all three values are in [0.0, 1.0]
    double h;
    double s;
    double v;
};

void printhsv(struct hsv hsv);
void printrgb(SDL_Color rgb);

struct hsv rgb2hsv(SDL_Color rgb);
SDL_Color hsv2rgb(struct hsv hsv);

SDL_Color blend(SDL_Color a, SDL_Color b, bool hsv);
SDL_Color hue2rgb(float h);
SDL_Color adjust_brightness(SDL_Color clr, int brightness);
SDL_Color hex2clr(char *str, file_t *f);
SDL_Color random_color();

#endif
