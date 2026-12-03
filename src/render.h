#ifndef RENDER_H
#define RENDER_H

#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>

enum dir {UP, DOWN, LEFT, RIGHT};
typedef enum align {ALIGN_LEFT, ALIGN_CENTER, ALIGN_RIGHT, ALIGN_TOP, ALIGN_BOTTOM} align_t;

typedef struct screen {
    SDL_Window *win;
    SDL_Renderer *rend;
} screen_t;

typedef struct rect {
    SDL_FRect rect;
    SDL_Color clr;
} rect_t;

const SDL_DisplayMode *get_display_mode(screen_t *screen);

rect_t make_rect(float x, float y, float w, float h, SDL_Color clr);

void shrink_rect(rect_t *rect, int px);

SDL_Texture *load_image(screen_t *screen, char *path);
SDL_Texture *load_text(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int wrapwidth, TTF_HorizontalAlignment wrapalign);

void destroy_texture(SDL_Texture *text);
void render_texture(screen_t *screen, SDL_Texture *text, float x, float y, float w, float h);
void render_texture_aligned(screen_t *screen, SDL_Texture *text, float x, float y, align_t halign, align_t valign);

void render_rectangle(screen_t *screen, rect_t *rect, bool fill);
void render_triangle(screen_t *screen, int verts[3][2], SDL_Color clr);
void render_triangle_cardinal(screen_t *screen, int x, int y, int b, int h, enum dir direction, SDL_Color clr);

int render_text(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int x, int y, align_t align);
int render_text_wrapped(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int x, int y, align_t align, int wrapwidth, TTF_HorizontalAlignment wrapalign);
int render_text_smart(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int x, int y, align_t halign, align_t valign, int wrapwidth, TTF_HorizontalAlignment wrapalign);

#endif
