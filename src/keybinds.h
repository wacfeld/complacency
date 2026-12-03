// submodule of input.c which provides an abstraction for keyboard/controller inputs

#ifndef KEYBINDS_H
#define KEYBINDS_H

#define MASK(a) (1 << (a))

typedef struct game game_t;

enum keybind {KEY0, KEY1, KEY2, KEY3, KEY4, KEY5, KEY6, START, MENU, RESTART, LEFT_KEY, RIGHT_KEY, UP_KEY, DOWN_KEY, SHIFT_KEY};
#define QUIT_MASK MASK(SHIFT_KEY+1)

#define NUM_KEYBINDS 15
extern enum SDL_Scancode kb_bindings[NUM_KEYBINDS];

void read_keybinds(char *path);
void read_turntable_sensitivity(char *path);
uint32_t preprocess_event(game_t *game, SDL_Event *e);

#endif
