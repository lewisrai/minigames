#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "app_gol.h"
#include "colours.h"
#include "render.h"

#define MAP_WIDTH 90
#define MAP_HEIGHT 90

#define CELL_SIZE 4
#define GRID_LEFT 1
#define GRID_TOP 39
#define GRID_RIGHT (GRID_LEFT + MAP_WIDTH * CELL_SIZE)
#define GRID_BOTTOM (GRID_TOP + MAP_HEIGHT * CELL_SIZE)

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
static bool mouse_to_grid_index(float mouse_x, float mouse_y, size_t* index);
static void reset();

void gol_new() {
    gol.map_width = MAP_WIDTH;
    gol.map_height = MAP_HEIGHT;

    gol.map_visible = calloc(gol.map_width * gol.map_height, sizeof(bool));
    gol.map_copy = calloc(gol.map_width * gol.map_height, sizeof(bool));

    gol.update_counter = 0;
    gol.should_run = false;
}

void gol_update(Input* input) {
    if (gol.should_run == false) {
        if (input->left_mouse_button) {
            size_t index = 0;

            if (mouse_to_grid_index(input->mouse_x, input->mouse_y, &index)) {
                gol.map_visible[index] = true;
            }
        } else if (input->right_mouse_button) {
            size_t index = 0;

            if (mouse_to_grid_index(input->mouse_x, input->mouse_y, &index)) {
                gol.map_visible[index] = false;
            }
        }
        if (input->key_r_down) {
            reset();
        }
        if (input->key_s_down) {
            gol.should_run = true;
        }
    } else {
        if (input->key_s_down) {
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
    draw_background(COLOUR_DARK_GREY);

    draw_rectangle_border(0, 0, 640, 400, COLOUR_PINK);
    draw_rectangle_border(0, 38, 362, 362, COLOUR_PINK);

    draw_string("GAME OF LIFE", 7, 7, COLOUR_PINK, 5);

    draw_string("S - START", 392, 42, COLOUR_PINK, 4);
    draw_string("D - STOP", 392, 66, COLOUR_PINK, 4);
    draw_string("R - RESET", 392, 90, COLOUR_PINK, 4);

    draw_string("STATE:", 392, 140, COLOUR_PINK, 2);

    if (gol.should_run) {
        draw_string("RUNNING", 392, 152, COLOUR_PINK, 4);
    } else {
        draw_string("PAUSED", 392, 152, COLOUR_PINK, 4);
    }

    for (size_t y = 0; y < gol.map_height; y++) {
        for (size_t x = 0; x < gol.map_width; x++) {
            if (gol.map_visible[y * gol.map_width + x]) {
                draw_rectangle(CELL_SIZE * (int32_t)x + 1, CELL_SIZE * (int32_t)y + GRID_TOP,
                               CELL_SIZE, CELL_SIZE, COLOUR_GREEN);
            } else {
                draw_rectangle(CELL_SIZE * (int32_t)x + 1, CELL_SIZE * (int32_t)y + GRID_TOP,
                               CELL_SIZE, CELL_SIZE, COLOUR_DARK_GREY);
            }
        }
    }
}

void gol_close() {
    free(gol.map_visible);
    gol.map_visible = nullptr;
    free(gol.map_copy);
    gol.map_copy = nullptr;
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

static bool mouse_to_grid_index(float mouse_x, float mouse_y, size_t* index) {
    if (mouse_x < GRID_LEFT || mouse_x >= GRID_RIGHT || mouse_y < GRID_TOP ||
        mouse_y >= GRID_BOTTOM) {
        return false;
    }

    *index = (size_t)((mouse_y - GRID_TOP) / CELL_SIZE) * gol.map_width +
             (size_t)((mouse_x - GRID_LEFT) / CELL_SIZE);

    return true;
}

static void reset() {
    memset(gol.map_visible, 0, sizeof(bool) * gol.map_width * gol.map_height);
    memset(gol.map_copy, 0, sizeof(bool) * gol.map_width * gol.map_height);
}
