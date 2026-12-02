#ifndef MINIGAMES_INCLUDE_APP_GOL_H
#define MINIGAMES_INCLUDE_APP_GOL_H

#include <stdint.h>

void gol_close();
void gol_new();
void gol_render();
void gol_update(uint8_t* keyboard_state, float mouse_x, float mouse_y);

#endif
