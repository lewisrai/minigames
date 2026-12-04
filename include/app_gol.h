#ifndef MINIGAMES_INCLUDE_APP_GOL_H
#define MINIGAMES_INCLUDE_APP_GOL_H

#include <stdint.h>

#include "input.h"

void gol_close();
void gol_new();
void gol_render();
void gol_update(Input* input);

#endif
