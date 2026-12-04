#ifndef MINIGAMES_INCLUDE_LAUNCHER_H
#define MINIGAMES_INCLUDE_LAUNCHER_H

#include <stdint.h>

#include "input.h"

void launcher_new(uint32_t* bitmap_data, int32_t bitmap_width, int32_t bitmap_height);
void launcher_update(Input* input);

#endif
