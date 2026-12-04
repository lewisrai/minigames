#ifndef MINIGAMES_INCLUDE_APP_WFC_H
#define MINIGAMES_INCLUDE_APP_WFC_H

#include <stddef.h>
#include <stdint.h>

#include "input.h"

#define UNIQUE_STATES 5

typedef struct TileData {
    size_t unique_states;
    uint8_t edge_right[UNIQUE_STATES];
    uint8_t edge_top[UNIQUE_STATES];
    uint8_t edge_left[UNIQUE_STATES];
    uint8_t edge_bottom[UNIQUE_STATES];
} TileData;

void wfc_close();
void wfc_new();
void wfc_render();
void wfc_update(Input* input);

#endif
