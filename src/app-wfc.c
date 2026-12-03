#include <stdint.h>
#include <stdlib.h>
#include <time.h>

#include "app_wfc.h"
#include "render.h"

#define MAP_WIDTH 40
#define MAP_HEIGHT 40
#define KEY_RESTART 0x52 // R

typedef struct TileState {
    uint8_t possible_states;
    uint8_t state;
    bool collapsed;
} TileState;

extern const TileData tile_data;
extern const TextureTile tile_textures[5];

static struct WFC {
    TileState* map;

    size_t map_width;
    size_t map_height;

    int32_t percentage_complete;
    bool should_run;
} wfc = {0};

static void collapse_surrounding_states(size_t index);
static void determine_state(size_t index, size_t entropy);
static size_t get_entropy(uint8_t possible_states);
static size_t get_random_value(size_t low, size_t high);
static void reset();

void wfc_new() {
    srand((uint32_t)time(nullptr));
    rand();

    wfc.map_width = MAP_WIDTH;
    wfc.map_height = MAP_HEIGHT;

    wfc.map = calloc(wfc.map_width * wfc.map_height, sizeof(TileState));

    reset();
}

void wfc_update(uint8_t* keyboard_state) {
    if (keyboard_state[KEY_RESTART] && !wfc.should_run) {
        reset();
    }

    if (!wfc.should_run) {
        return;
    }

    bool all_collapsed = true;

    for (size_t i = 0; i < wfc.map_width * wfc.map_height; i++) {
        if (!wfc.map[i].collapsed) {
            all_collapsed = false;
            break;
        }
    }

    if (all_collapsed) {
        wfc.should_run = false;
        return;
    }

    for (size_t i = 0; i < wfc.map_width * wfc.map_height; i++) {
        if (wfc.map[i].collapsed) {
            collapse_surrounding_states(i);
        }
    }

    size_t entropy = SIZE_MAX;
    size_t lowest_entropy = tile_data.unique_states;
    size_t lowest_entropy_count = 0;

    for (size_t i = 0; i < wfc.map_width * wfc.map_height; i++) {
        if (!wfc.map[i].collapsed) {
            entropy = get_entropy(wfc.map[i].possible_states);

            if (entropy == lowest_entropy) {
                lowest_entropy_count++;
            } else if (entropy < lowest_entropy) {
                lowest_entropy = entropy;
                lowest_entropy_count = 1;
            }
        }
    }

    if (lowest_entropy == 0) {
        wfc.should_run = false;
        return;
    }

    size_t random_index = get_random_value(1, lowest_entropy_count);
    size_t collapse_index = 0;

    for (size_t i = 0; random_index > 0; i++) {
        entropy = get_entropy(wfc.map[i].possible_states);

        if (entropy == lowest_entropy) {
            collapse_index = i;
            random_index--;
        }
    }

    determine_state(collapse_index, entropy);

    size_t total_collapsed = 0;

    for (size_t i = 0; i < wfc.map_width * wfc.map_height; i++) {
        if (wfc.map[i].collapsed) {
            total_collapsed++;
        }
    }

    wfc.percentage_complete = (int32_t)(total_collapsed * 100 / (wfc.map_width * wfc.map_height));
}

void wfc_render() {
    draw_background(0xFF111111);

    draw_rectangle_border(0, 0, 640, 400, 0xFFFF99FF);
    draw_rectangle_border(0, 38, 362, 362, 0xFFFF99FF);

    draw_string("WFC", 7, 7, 0xFFFF99FF, 5);
    draw_string("R - RESET", 392, 42, 0xFFFF99FF, 4);

    draw_string("STATE:", 392, 92, 0xFFFF99FF, 2);

    if (wfc.percentage_complete == 100) {
        draw_string("COMPLETE!", 392, 104, 0xFFFF99FF, 4);
    } else if (wfc.should_run == false) {
        draw_string("FAILED!", 392, 104, 0xFFFF99FF, 4);
    } else {
        draw_string("RUNNING", 392, 104, 0xFFFF99FF, 4);
    }

    draw_string("PERCENTAGE COMPLETE:", 392, 128, 0xFFFF99FF, 2);

    draw_integer(wfc.percentage_complete, 392, 140, 0xFFFF99FF, 4);

    for (size_t y = 0; y < wfc.map_height; y++) {
        for (size_t x = 0; x < wfc.map_width; x++) {
            size_t i = y * wfc.map_width + x;

            if (wfc.map[i].collapsed) {
                draw_texture(&tile_textures[wfc.map[i].state], 9 * (int32_t)x + 1,
                             9 * (int32_t)y + 39, 9, 9);
            } else if (wfc.map[i].possible_states == 0) {
                draw_rectangle(9 * (int32_t)x + 1, 9 * (int32_t)y + 39, 9, 9, 0xFFFF1111);
            }
        }
    }
}

void wfc_close() {
    free(wfc.map);
    wfc.map = nullptr;
}

static void collapse_surrounding_states(size_t index) {
    const uint8_t state = wfc.map[index].state;

    int32_t i = (int32_t)index - 1;

    if ((i >= 0) && (!wfc.map[i].collapsed) && (!(index % wfc.map_width == 0))) {
        for (size_t j = 0; j < tile_data.unique_states; j++) {
            if (tile_data.edge_left[state] != tile_data.edge_right[j]) {
                wfc.map[i].possible_states &= (uint8_t)~(1 << j);
            }
        }
    }

    i = (int32_t)index + 1;

    if ((i >= 0) && (!wfc.map[i].collapsed) && (!((index + 1) % wfc.map_width == 0))) {
        for (size_t j = 0; j < tile_data.unique_states; j++) {
            if (tile_data.edge_right[state] != tile_data.edge_left[j]) {
                wfc.map[i].possible_states &= (uint8_t)~(1 << j);
            }
        }
    }

    i = (int32_t)index - (int32_t)wfc.map_width;

    if ((i >= 0) && (!wfc.map[i].collapsed)) {
        for (size_t j = 0; j < tile_data.unique_states; j++) {
            if (tile_data.edge_top[state] != tile_data.edge_bottom[j]) {
                wfc.map[i].possible_states &= (uint8_t)~(1 << j);
            }
        }
    }

    i = (int32_t)index + (int32_t)wfc.map_width;

    if ((i >= 0) && (!wfc.map[i].collapsed)) {
        for (size_t j = 0; j < tile_data.unique_states; j++) {
            if (tile_data.edge_bottom[state] != tile_data.edge_top[j]) {
                wfc.map[index + wfc.map_width].possible_states &= (uint8_t)~(1 << j);
            }
        }
    }
}

static size_t get_random_value(size_t low, size_t high) {
    return ((size_t)rand() % (high - low + 1)) + low;
}

static void reset() {
    uint8_t all_possible_states = 1;

    for (size_t i = 0; i < tile_data.unique_states; i++) {
        all_possible_states *= 2;
    }

    all_possible_states -= 1;

    for (size_t i = 0; i < wfc.map_width * wfc.map_height; i++) {
        wfc.map[i].possible_states = all_possible_states;
        wfc.map[i].state = 0;
        wfc.map[i].collapsed = false;
    }

    const size_t random_index = get_random_value(0, wfc.map_width * wfc.map_height - 1);

    wfc.map[random_index].possible_states = 0;
    wfc.map[random_index].state = (uint8_t)get_random_value(0, tile_data.unique_states - 1);
    wfc.map[random_index].collapsed = true;

    wfc.should_run = true;
}

static size_t get_entropy(uint8_t possible_states) {
    size_t entropy = 0;

    while (possible_states > 0) {
        entropy += possible_states & 0x01;
        possible_states >>= 1;
    }

    return entropy;
}

static void determine_state(size_t index, size_t entropy) {
    size_t random_state = get_random_value(1, (size_t)entropy);

    uint8_t possible_states = wfc.map[index].possible_states;
    uint8_t state = 0;

    while (true) {
        if (possible_states & 0x01) {
            random_state--;

            if (random_state == 0) {
                wfc.map[index].possible_states = 0x00;
                wfc.map[index].state = state;
                wfc.map[index].collapsed = true;
                return;
            }
        }

        state++;
        possible_states >>= 1;
    }
}
