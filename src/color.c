#include <SDL3/SDL.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#include "color.h"
#include "util.h"

// internal helper struct
struct rgb {
    // all three values are in [0.0, 1.0]
    double r;
    double g;
    double b;
};

void printhsv(struct hsv hsv) {
    printf("h=%.2f, s=%.2f, v=%.2f\n", hsv.h * 360, hsv.s, hsv.v);
}

void printrgb(SDL_Color rgb) {
    printf("%02x%02x%02x\n", rgb.r, rgb.g, rgb.b);
}

// floating point modulo that always returns a non-negative value
static inline double pmod(double a, double b) {
    return fmod(fmod(a, b) + b, b);
}

struct hsv rgb2hsv(SDL_Color rgb) {
    double r = (double) rgb.r / 255;
    double g = (double) rgb.g / 255;
    double b = (double) rgb.b / 255;

    double maxc = fmax3(r, g, b);
    double minc = fmin3(r, g, b);
    double rangec = maxc - minc;
    double v = maxc;

    if(minc == maxc) {
        return (struct hsv) {0.0, 0.0, v};
    }

    double s = rangec / maxc;
    double rc = (maxc - r) / rangec;
    double gc = (maxc - g) / rangec;
    double bc = (maxc - b) / rangec;

    double h;
    if(r == maxc) {
        h = bc - gc;
    } else if(g == maxc) {
        h = 2.0 + rc - bc;
    } else {
        h = 4.0 + gc - rc;
    }
    h = pmod(h / 6.0, 1.0);

    return (struct hsv) {h, s, v};
}

struct rgb hsv2rgb_help(struct hsv hsv) {
    double h=hsv.h, s=hsv.s, v=hsv.v;

    if(s == 0) {
        return (struct rgb) {v, v, v};
    }

    int i = (int) (h * 6.0);
    double f = (h * 6.0) - i;
    double p = v * (1.0 - s);
    double q = v * (1.0 - s * f);
    double t = v * (1.0 - s * (1.0 - f));
    i %= 6;

    switch(i) {
        case 0:
            return (struct rgb) {v, t, p};
        case 1:
            return (struct rgb) {q, v, p};
        case 2:
            return (struct rgb) {p, v, t};
        case 3:
            return (struct rgb) {p, q, v};
        case 4:
            return (struct rgb) {t, p, v};
        case 5:
            return (struct rgb) {v, p, q};
    };

    log_msg("unreachable state reached in hsv2rgb_help() when converting HSV color %f, %f, %f -- exiting\n", h, s, v);
    exit(1);
}

SDL_Color hsv2rgb(struct hsv hsv) {
    struct rgb rgb = hsv2rgb_help(hsv);
    return (SDL_Color) {(int) (rgb.r * 255), (int) (rgb.g * 255), (int) (rgb.b * 255), 255};
}

SDL_Color blend_rgb(SDL_Color a, SDL_Color b) {
    SDL_Color temp = {
        .r = (a.r + b.r) / 2,
        .g = (a.g + b.g) / 2,
        .b = (a.b + b.b) / 2,
        .a = (a.a + b.a) / 2
    };
    return temp;
}

static inline double mean(double a, double b) {
    return (a + b) / 2;
}

// given two angles (where 0.0 is 0 deg and 1.0 is 360 deg), find their midpoint
static inline double avg_hue(double a, double b) {
    double midpoint = mean(a, b);
    double other_midpoint = pmod(midpoint + 0.5, 1.0);

    double dist1 = fmin(fabs(a - midpoint), fabs(b - midpoint));
    double dist2 = fmin(fabs(a - other_midpoint), fabs(b - other_midpoint));

    if(dist1 < dist2) {
        return midpoint;
    } else {
        return other_midpoint;
    }
}

SDL_Color blend_hsv(SDL_Color a, SDL_Color b) {
    struct hsv x = rgb2hsv(a);
    struct hsv y = rgb2hsv(b);
    struct hsv z = {
        avg_hue(x.h, y.h),
        mean(x.s, y.s),
        mean(x.v, y.v)
    };
    return hsv2rgb(z);
}

SDL_Color blend(SDL_Color a, SDL_Color b, bool hsv) {
    if(hsv) {
        return blend_hsv(a, b);
    } else {
        return blend_rgb(a, b);
    }
}

SDL_Color hue2rgb(float h) {
    float kr = pmod(5+h*6, 6);
    float kg = pmod(3+h*6, 6);
    float kb = pmod(1+h*6, 6);

    float r = 1 - fmax(fmin3(kr, 4-kr, 1), 0);
    float g = 1 - fmax(fmin3(kg, 4-kg, 1), 0);
    float b = 1 - fmax(fmin3(kb, 4-kb, 1), 0);

    int red = r * 255;
    int green = g * 255;
    int blue = b * 255;
    SDL_Color clr = {.r=red, .g=green, .b=blue, .a=255};
    return clr;
}

// convert an RGB string into an SDL_Color
SDL_Color hex2clr(char *str, file_t *f) {
    if(strlen(str) != 6) {
        parser_error(f, "expected 6-digit hex-string, received %s\n", str);
    }

    uint32_t hex_clr;
    sscanf(str, "%x", &hex_clr);

    int r = hex_clr >> 16;
    int g = (hex_clr >> 8) & 0xFF;
    int b = hex_clr & 0xFF;
    int a = 255;

    SDL_Color clr = {.r=r, .g=g, .b=b, .a=a};
    return clr;
}

SDL_Color random_color() {
    float h = (float) (rand() % 1000) / 1000;
    return hue2rgb(h);
}

SDL_Color adjust_brightness(SDL_Color clr, int brightness) {
    clr.r = clr.r * brightness / 255;
    clr.g = clr.g * brightness / 255;
    clr.b = clr.b * brightness / 255;
    return clr;
}

