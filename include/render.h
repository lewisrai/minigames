#ifndef MINIGAMES_INCLUDE_RENDER_H
#define MINIGAMES_INCLUDE_RENDER_H

#include <stdint.h>

#define TEXTURE_TILE_WIDTH 3
#define TEXTURE_TILE_HEIGHT 3
#define TEXTURE_TILE_SIZE (TEXTURE_TILE_WIDTH * TEXTURE_TILE_HEIGHT)

typedef struct TextureTile {
    uint32_t data[TEXTURE_TILE_SIZE];
    int32_t width;
    int32_t height;
} TextureTile;

void configure_bitmap(uint32_t* data, int32_t width, int32_t height);
void draw_background(uint32_t colour);
void draw_integer(int32_t number, int32_t x, int32_t y, uint32_t colour, int32_t scale);
void draw_rectangle(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t colour);
void draw_rectangle_border(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t colour);
void draw_string(char* buffer, int32_t x, int32_t y, uint32_t colour, int32_t scale);
void draw_texture(const TextureTile* texture, int32_t x, int32_t y, int32_t width, int32_t height);

#endif
