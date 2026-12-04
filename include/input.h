#ifndef MINIGAMES_INCLUDE_INPUT_H
#define MINIGAMES_INCLUDE_INPUT_H

typedef struct Input {
    bool key_escape_down;
    bool key_f11_down;

    bool key_d_down;
    bool key_e_down;
    bool key_q_down;
    bool key_r_down;
    bool key_s_down;

    bool left_mouse_button;
    bool right_mouse_button;

    float mouse_x;
    float mouse_y;
} Input;

#endif
