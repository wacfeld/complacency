#include "render.h"
#include "log.h"

const SDL_DisplayMode *get_display_mode(screen_t *screen) {
    SDL_DisplayID id = SDL_GetDisplayForWindow(screen->win);
    return SDL_GetCurrentDisplayMode(id);
}

rect_t make_rect(float x, float y, float w, float h, SDL_Color clr) {
    rect_t rect = {
        .rect = {.x=x, .y=y, .w=w, .h=h},
        .clr = clr
    };
    return rect;
}

void shrink_rect(rect_t *rect, int px) {
    rect->rect.x += px;
    rect->rect.y += px;
    rect->rect.w -= 2*px;
    rect->rect.h -= 2*px;
}

SDL_Texture *load_text(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int wrapwidth, TTF_HorizontalAlignment wrapalign) {
    if(wrapalign != TTF_HORIZONTAL_ALIGN_INVALID) {
        TTF_SetFontWrapAlignment(font, wrapalign);
    }
    SDL_Surface *surf = TTF_RenderText_Blended_Wrapped(font, str, 0, clr, wrapwidth);

    if(surf == NULL) {
        log_msg("Unable to render text surface! SDL_ttf Error: %s\n", SDL_GetError());
        return NULL;
    }

    else {
        SDL_Texture *text = SDL_CreateTextureFromSurface(screen->rend, surf);

        if(text == NULL) {
            log_msg("Unable to create texture from rendered text! SDL_Error: %s\n", SDL_GetError());
        }

        SDL_DestroySurface(surf);
        return text;
    }
}

int render_text(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int x, int y, align_t align) {
    return render_text_wrapped(screen, font, str, clr, x, y, align, 0, TTF_HORIZONTAL_ALIGN_INVALID);
}

// try to render text without wrapping. if it exceeds the specified wrap width, try again with wrapping
// this way we can return the true width of the rendered text instead of just returning the wrap width every time
int render_text_smart(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int x, int y, align_t halign, align_t valign, int wrapwidth, TTF_HorizontalAlignment wrapalign) {
    SDL_Texture *text = load_text(screen, font, str, clr, 0, TTF_HORIZONTAL_ALIGN_INVALID);
    if(text == NULL) {
        return 0;
    }

    if(text->w > wrapwidth) {
        destroy_texture(text);
        text = NULL;
        text = load_text(screen, font, str, clr, wrapwidth, wrapalign);
    }

    if(text == NULL) {
        return 0;
    }

    int w = text->w;
    render_texture_aligned(screen, text, x, y, halign, valign);

    destroy_texture(text);
    text = NULL;
    return w;
}

// returns the width of the rendered text
int render_text_wrapped(screen_t *screen, TTF_Font *font, const char *str, SDL_Color clr, int x, int y, align_t halign, int wrapwidth, TTF_HorizontalAlignment wrapalign) {
    SDL_Texture *text = load_text(screen, font, str, clr, wrapwidth, wrapalign);
    if(text == NULL) {
        return 0;
    }
    
    int w = text->w;
    render_texture_aligned(screen, text, x, y, halign, ALIGN_TOP);

    destroy_texture(text);
    text = NULL;
    return w;
}

SDL_Texture *load_image(screen_t *screen, char *path) {
    SDL_Surface *surf = IMG_Load(path);

    if(surf == NULL) {
        log_msg("Unabled to load image %s! SDL_image error: %s\n", path, SDL_GetError());
        return NULL;
    }

    else {
        SDL_Texture *text = SDL_CreateTextureFromSurface(screen->rend, surf);

        if(text == NULL) {
            log_msg("Unable to create texture from surface! SDL error: %s\n", SDL_GetError());
        }

        SDL_DestroySurface(surf);
        return text;
    }
}

void destroy_texture(SDL_Texture *text) {
    SDL_DestroyTexture(text);
}

void render_texture_aligned(screen_t *screen, SDL_Texture *text, float x, float y, align_t halign, align_t valign) {
    int w = text->w, h = text->h;

    int x0;
    switch(halign) {
        case ALIGN_LEFT:    x0 = x;         break;
        case ALIGN_CENTER:  x0 = x - w/2;   break;
        case ALIGN_RIGHT:   x0 = x - w;     break;
        default:       x0 = x;         break;
    }

    int y0;
    switch(valign) {
        case ALIGN_TOP:     y0 = y;         break;
        case ALIGN_CENTER:  y0 = y - h/2;   break;
        case ALIGN_BOTTOM:  y0 = y - h;       break;
        default:       y0 = y;         break;
    }

    render_texture(screen, text, x0, y0, w, h);
}


void render_texture(screen_t *screen, SDL_Texture *text, float x, float y, float w, float h) {
    SDL_FRect dest = {.x=x, .y=y, .w=text->w, .h=text->h};
    
    if(w > 0) {
        dest.w = w;
    }
    if(h > 0) {
        dest.h = h;
    }

    SDL_RenderTexture(screen->rend, text, NULL, &dest);
}

void render_rectangle(screen_t *screen, rect_t *rect, bool fill) {
    SDL_Color clr = rect->clr;
    SDL_SetRenderDrawColor(screen->rend, clr.r, clr.g, clr.b, clr.a);

    if(fill) {
        SDL_RenderFillRect(screen->rend, &rect->rect);
    } else {
        SDL_RenderRect(screen->rend, &rect->rect);
    }
}

void render_triangle(screen_t *screen, int verts[3][2], SDL_Color clr) {
    SDL_FColor fclr = {
        .r = (float) clr.r / 255,
        .g = (float) clr.g / 255,
        .b = (float) clr.b / 255,
        .a = (float) clr.a / 255,
    };

    SDL_Vertex vertices[3] = {
        {.position = {.x=verts[0][0], .y=verts[0][1]}, .color = fclr},
        {.position = {.x=verts[1][0], .y=verts[1][1]}, .color = fclr},
        {.position = {.x=verts[2][0], .y=verts[2][1]}, .color = fclr}
    };

    SDL_RenderGeometry(screen->rend, NULL, vertices, 3, NULL, 0);
}

// render a triangle pointing in a cardinal direction
// x, y are coordinates of the center of the base
// b is base, h is height
void render_triangle_cardinal(screen_t *screen, int x, int y, int b, int h, enum dir direction, SDL_Color clr) {
    if(direction == UP) {
        int tri[3][2] = {
            {x - b/2, y},
            {x + b/2, y},
            {x, y - h}
        };
        render_triangle(screen, tri, clr);
    }

    if(direction == DOWN) {
        int tri[3][2] = {
            {x - b/2, y},
            {x + b/2, y},
            {x, y + h}
        };
        render_triangle(screen, tri, clr);
    }

    if(direction == LEFT) {
        int tri[3][2] = {
            {x, y + b/2},
            {x, y - b/2},
            {x - h, y}
        };
        render_triangle(screen, tri, clr);
    }

    if(direction == RIGHT) {
        int tri[3][2] = {
            {x, y + b/2},
            {x, y - b/2},
            {x + h, y}
        };
        render_triangle(screen, tri, clr);
    }
}
