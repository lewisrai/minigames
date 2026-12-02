#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "app_gol.h"
#include "render.h"

#define MAP_WIDTH 90
#define MAP_HEIGHT 90
#define KEY_ADD_TILE 0x01    // LMB
#define KEY_REMOVE_TILE 0x02 // RMB
#define KEY_RESET 0x52       // R
#define KEY_START 0x53       // S
#define KEY_STOP 0x44        // D
#define FRAMES_TO_UPDATE 4

static struct GOL {
    bool* map_visible;
    bool* map_copy;

    size_t map_width;
    size_t map_height;

    uint8_t update_counter;
    bool should_run;
} gol = {0};

static uint8_t get_neighbours(size_t x, size_t y);
static void reset();

void gol_new() {
    gol.map_width = MAP_WIDTH;
    gol.map_height = MAP_HEIGHT;

    gol.map_visible = malloc(sizeof(bool) * gol.map_width * gol.map_height);
    gol.map_copy = malloc(sizeof(bool) * gol.map_width * gol.map_height);

    gol.update_counter = 0;
    gol.should_run = false;
}

void gol_update(uint8_t* keyboard_state, float mouse_x, float mouse_y) {
    if (gol.should_run == false) {
        if (keyboard_state[KEY_ADD_TILE]) {
            if (mouse_x >= 1 && mouse_x < 361 && mouse_y >= 39 && mouse_y < 399) {
                gol.map_visible[(size_t)((mouse_y - 39) / 4) * gol.map_width +
                                (size_t)((mouse_x - 1) / 4)] = true;
            }
        } else if (keyboard_state[KEY_REMOVE_TILE]) {
            if (mouse_x >= 1 && mouse_x < 361 && mouse_y >= 39 && mouse_y < 399) {
                gol.map_visible[(size_t)((mouse_y - 39) / 4) * gol.map_width +
                                (size_t)((mouse_x - 1) / 4)] = false;
            }
        }
        if (keyboard_state[KEY_RESET]) {
            reset();
        }
        if (keyboard_state[KEY_START]) {
            gol.should_run = true;
        }
    } else {
        if (keyboard_state[KEY_STOP]) {
            gol.should_run = false;
        }

        gol.update_counter += 1;

        if (gol.update_counter < FRAMES_TO_UPDATE) {
            return;
        }

        gol.update_counter = 0;

        memcpy(gol.map_copy, gol.map_visible, sizeof(bool) * gol.map_width * gol.map_height);

        for (size_t y = 0; y < gol.map_height; y++) {
            for (size_t x = 0; x < gol.map_width; x++) {
                size_t i = y * gol.map_width + x;
                uint8_t neighbours = get_neighbours(x, y);

                gol.map_visible[i] = neighbours == 3 || (neighbours == 2 && gol.map_copy[i]);
            }
        }
    }
}

void gol_render() {
    draw_background(0xFF111111);

    draw_rectangle_border(0, 0, 640, 400, 0xFFFF99FF);
    draw_rectangle_border(0, 38, 362, 362, 0xFFFF99FF);

    draw_string("GAME OF LIFE", 7, 7, 0xFFFF99FF, 5);

    draw_string("S - START", 392, 42, 0xFFFF99FF, 4);
    draw_string("D - STOP", 392, 66, 0xFFFF99FF, 4);
    draw_string("R - RESET", 392, 90, 0xFFFF99FF, 4);

    draw_string("STATE:", 392, 140, 0xFFFF99FF, 2);

    if (gol.should_run) {
        draw_string("RUNNING", 392, 152, 0xFFFF99FF, 4);
    } else {
        draw_string("PAUSED", 392, 152, 0xFFFF99FF, 4);
    }

    for (size_t y = 0; y < gol.map_height; y++) {
        for (size_t x = 0; x < gol.map_width; x++) {
            if (gol.map_visible[y * gol.map_width + x]) {
                draw_rectangle(4 * (int32_t)x + 1, 4 * (int32_t)y + 39, 4, 4, 0xFF99FF99);
            } else {
                draw_rectangle(4 * (int32_t)x + 1, 4 * (int32_t)y + 39, 4, 4, 0xFF111111);
            }
        }
    }
}

void gol_close() {
    free(gol.map_visible);
    gol.map_visible = NULL;
    free(gol.map_copy);
    gol.map_copy = NULL;
}

static uint8_t get_neighbours(size_t x, size_t y) {
    const int32_t x_offset[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    const int32_t y_offset[8] = {1, 1, 0, -1, -1, -1, 0, 1};
    const int32_t map_width = (int32_t)gol.map_width;
    const int32_t map_height = (int32_t)gol.map_height;

    uint8_t neighbours = 0;

    for (size_t i = 0; i < 8; i++) {
        int32_t check_x = (int32_t)x + x_offset[i];
        int32_t check_y = (int32_t)y + y_offset[i];

        if (check_x >= 0 && check_x < map_width && check_y >= 0 && check_y < map_height) {
            if (gol.map_copy[check_y * map_width + check_x]) {
                neighbours++;
            }
        }
    }

    return neighbours;
}

static void reset() {
    memset(gol.map_visible, 0, sizeof(bool) * gol.map_width * gol.map_height);
    memset(gol.map_copy, 0, sizeof(bool) * gol.map_width * gol.map_height);
}
