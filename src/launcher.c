#include <stdint.h>

#include "app_gol.h"
#include "app_wfc.h"
#include "launcher.h"
#include "render.h"

#define KEY_SWITCH_LEFT 0x51  // Q
#define KEY_SWITCH_RIGHT 0x45 // E

typedef enum State { stateMenu, stateGOL, stateWFC } State;

static struct Launcher {
    State state;
    bool allow_switch;
} launcher = {0};

void launcher_new(uint32_t* bitmap_data, int32_t bitmap_width, int32_t bitmap_height) {
    configure_bitmap(bitmap_data, bitmap_width, bitmap_height);
}

void launcher_update(uint8_t* keyboard_state, float mouse_x, float mouse_y) {
    switch (launcher.state) {
    case stateMenu:
        if (keyboard_state[KEY_SWITCH_LEFT] && launcher.allow_switch) {
            launcher.state = stateGOL;
            gol_new();
            break;
        }
        if (keyboard_state[KEY_SWITCH_RIGHT] && launcher.allow_switch) {
            launcher.state = stateWFC;
            wfc_new();
            break;
        }

        draw_background(0xFF111111);
        draw_rectangle_border(0, 0, 640, 400, 0xFFFF99FF);
        draw_string("MENU", 7, 7, 0xFFFF99FF, 5);
        draw_string("Q - PREVIOUS APP", 31, 62, 0xFFFF99FF, 4);
        draw_string("E - NEXT APP", 31, 86, 0xFFFF99FF, 4);
        break;

    case stateGOL:
        if (keyboard_state[KEY_SWITCH_LEFT] && launcher.allow_switch) {
            launcher.state = stateMenu;
            gol_close();
            break;
        }
        if (keyboard_state[KEY_SWITCH_RIGHT] && launcher.allow_switch) {
            launcher.state = stateWFC;
            gol_close();
            wfc_new();
            break;
        }

        gol_update(keyboard_state, mouse_x, mouse_y);
        gol_render();
        break;

    case stateWFC:
        if (keyboard_state[KEY_SWITCH_LEFT] && launcher.allow_switch) {
            launcher.state = stateGOL;
            wfc_close();
            gol_new();
            break;
        }
        if (keyboard_state[KEY_SWITCH_RIGHT] && launcher.allow_switch) {
            launcher.state = stateMenu;
            wfc_close();
            break;
        }

        wfc_update(keyboard_state);
        wfc_render();
        break;
    }

    launcher.allow_switch = !(keyboard_state[KEY_SWITCH_LEFT] || keyboard_state[KEY_SWITCH_RIGHT]);
}
