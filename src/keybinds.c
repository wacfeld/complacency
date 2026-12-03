#include <stdio.h>

#include <SDL3/SDL.h>

#include "keybinds.h"
#include "log.h"
#include "lexer.h"
#include "game.h"

// 1310 -> ~50 counts per revolution
// #define AXIS_THRESHOLD 1310
const int DEFAULT_COUNT = 50;
// const int DEFAULT_THRESHOLD = 65536/DEFAULT_COUNT;
int axis_threshold = 65536 / DEFAULT_COUNT;

// https://wiki.libsdl.org/SDL3/SDL_Scancode
// fall back on this if keybinds.txt not found/unreadable
static const enum SDL_Scancode default_kb_bindings[NUM_KEYBINDS] = {
    [KEY0] = SDL_SCANCODE_S,
    [KEY1] = SDL_SCANCODE_D,
    [KEY2] = SDL_SCANCODE_F,
    [KEY3] = SDL_SCANCODE_SPACE,
    [KEY4] = SDL_SCANCODE_J,
    [KEY5] = SDL_SCANCODE_K,
    [KEY6] = SDL_SCANCODE_L,
    [START] = SDL_SCANCODE_RETURN,
    [MENU] = SDL_SCANCODE_M,
    [RESTART] = SDL_SCANCODE_R,
    [LEFT_KEY] = SDL_SCANCODE_LEFT,
    [RIGHT_KEY] = SDL_SCANCODE_RIGHT,
    [UP_KEY] = SDL_SCANCODE_UP,
    [DOWN_KEY] = SDL_SCANCODE_DOWN,
    [SHIFT_KEY] = SDL_SCANCODE_LSHIFT
};

// a IIDX controller has 11 buttons
// 7 are for gameplay and 4 are for menuing
// it also has a turntable which controls a joystick axis which we use for up/down arrow keys
static const int iidx_bindings[NUM_KEYBINDS] = {
    [KEY0] = 0,
    [KEY1] = 1,
    [KEY2] = 2,
    [KEY3] = 3,
    [KEY4] = 4,
    [KEY5] = 5,
    [KEY6] = 6,
    // 7 missing
    [START] = 8,
    [RESTART] = 9,
    [MENU] = 10,
    [UP_KEY] = 10,
    [DOWN_KEY] = 11,

    [SHIFT_KEY] = -1,
    [LEFT_KEY] = -1,
    [RIGHT_KEY] = -1,
};

enum SDL_Scancode kb_bindings[NUM_KEYBINDS];

static inline uint32_t preprocess_keyboard(SDL_Event *e, game_t *game) {
    uint32_t flags = 0;
    uint32_t type = e->type;

    if(type == SDL_EVENT_KEY_DOWN || type == SDL_EVENT_KEY_UP) {
        enum SDL_Scancode code = e->key.scancode;

        for(int i = 0; i < NUM_KEYBINDS; i++) {
            // match found
            if(code == kb_bindings[i]) {
                // set flag to indicate key just pressed
                if(type == SDL_EVENT_KEY_DOWN) {
                    flags |= MASK(i);
                }

                // update the state of the binding
                game->keyboard_state[i] = (type == SDL_EVENT_KEY_DOWN) ? true : false;
            }
        }
    }

    return flags;
}

static inline uint32_t preprocess_controller(SDL_Event *e, game_t *game) {
    uint32_t flags = 0;
    uint32_t type = e->type;

    // handle buttons
    if(type == SDL_EVENT_JOYSTICK_BUTTON_DOWN || type == SDL_EVENT_JOYSTICK_BUTTON_UP) {
        uint8_t button = e->jbutton.button;

        for(int i = 0; i < NUM_KEYBINDS; i++) {
            if(button == iidx_bindings[i]) {
                if(type == SDL_EVENT_JOYSTICK_BUTTON_DOWN) {
                    flags |= MASK(i);
                }

                game->controller_state[i] = (type == SDL_EVENT_JOYSTICK_BUTTON_DOWN) ? true : false;
            }
        }
    }

    if(type == SDL_EVENT_JOYSTICK_AXIS_MOTION) {
        uint16_t value = (uint16_t) e->jaxis.value;
        int16_t delta = (int16_t) value - game->axis;
        if(delta <= -axis_threshold || delta >= axis_threshold) {
            game->axis = value;

            if(delta < 0) { // clockwise
                flags |= MASK(RIGHT_KEY);
            }
            else { // counter-clockwise
                flags |= MASK(LEFT_KEY);
            }
        }
    }

    return flags;
}

// responsibilities:
// - detect SDL_EVENT_QUIT
// - handle joystick adding/removal
// - detect keyboard inputs that correspond to keybindings
// - detect controller inputs that correspond to keybindings
//
// modifies:
// - two different keybind arrays in `game`, one for keyboard and one for controller
//
// returns:
// - a bit field indicating every just-pressed keybind (may be multiple of one key is bound to multiple actions)
// - a special flag also indicates if SDL_EVENT_QUIT was received
uint32_t preprocess_event(game_t *game, SDL_Event *e) {
    // check for quit
    if(e->type == SDL_EVENT_QUIT) {
        return QUIT_MASK;
    }

    // add joystick
    else if(e->type == SDL_EVENT_JOYSTICK_ADDED) {
        const SDL_JoystickID which = e->jdevice.which;
        SDL_Joystick *joystick = SDL_OpenJoystick(which);

        if(!joystick) {
            log_msg("Joystick #%u detected but could not be set up: %s\n", (unsigned int) which, SDL_GetError());
        }
    }

    // remove joystick
    else if(e->type == SDL_EVENT_JOYSTICK_REMOVED) {
        const SDL_JoystickID which = e->jdevice.which;
        SDL_Joystick *joystick = SDL_GetJoystickFromID(which);
        if (joystick) {
            SDL_CloseJoystick(joystick);
        }
    }

    // detect keybinds from keyboard and controller
    uint32_t flags = preprocess_keyboard(e, game);
    flags |= preprocess_controller(e, game);

    return flags;
}

// revert keyboard bindings to default
static void revert_kb_keybinds() {
    for(int i = 0; i < NUM_KEYBINDS; i++) {
        kb_bindings[i] = default_kb_bindings[i];
    }
}

void read_turntable_sensitivity(char *path) {
     FILE *fp = fopen(path, "r");
     if(fp == NULL) {
        log_msg("Could not open file %s for reading! Setting turntable sensitivity to %d\n", path, DEFAULT_COUNT);
        return;
     }

    file_t f = {.name = path, .line = 0};

    if(setjmp(f.jumpbuf)) { // if any errors occur during parsing we jump back to here
        fclose(fp);
        fp = NULL;
        log_msg("Error occurred while reading turntable sensitivity! Setting to %d\n", DEFAULT_COUNT);
        return;
    }

    char buf[BUF_LEN];
    readline(buf, BUF_LEN, fp, &f);
    int d;
    int c = sscanf(buf, "%d", &d);
    if(c != 1 || d < 5 || d > 1000) {
        parser_error(&f, "expected integer between 5 and 1000, received \"%s\"\n", buf);
    }

    axis_threshold = 65536 / d;

    fclose(fp);
    fp = NULL;
}

void read_keybinds(char *path) {
    FILE *fp = fopen(path, "r");
    if(fp == NULL) {
        log_msg("Could not open keybinds file %s for reading! Reverting to defaults\n", path);
        revert_kb_keybinds();
        return;
    }

    file_t f = {.name = path, .line = 0};

    if(setjmp(f.jumpbuf)) { // if any errors occur during parsing we jump back to here
        fclose(fp);
        log_msg("Error occurred while loading keybinds! Reverting to defaults\n");
        revert_kb_keybinds();
        return;
    }
    
    char buf[BUF_LEN];
    for(int i = 0; i < NUM_KEYBINDS; i++) {
        if(readline(buf, BUF_LEN, fp, &f) == false) {
            parser_error(&f, "expected %d keybinds, received %d\n", NUM_KEYBINDS, i);
        }

        int d;
        int c = sscanf(buf, "%d", &d);
        if(c != 1) {
            parser_error(&f, "expected scancode, received %s\n", buf);
        }
        kb_bindings[i] = d;
    }

    fclose(fp);
}
