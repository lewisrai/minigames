#include <stdint.h>
#include <stdio.h>

#include "render.h"

extern const uint32_t font[256];

static struct Bitmap {
    uint32_t* data;
    int32_t width;
    int32_t height;
} bitmap = {0};

static inline void draw_pixel(int32_t x, int32_t y, uint32_t colour);

void configure_bitmap(uint32_t* data, int32_t width, int32_t height) {
    bitmap.data = data;
    bitmap.width = width;
    bitmap.height = height;
}

void draw_background(uint32_t colour) {
    for (int32_t i = 0; i < bitmap.width * bitmap.height; i++) {
        bitmap.data[i] = colour;
    }
}

void draw_rectangle(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t colour) {
    for (int32_t y1 = y; y1 < y + height; y1++) {
        for (int32_t x1 = x; x1 < x + width; x1++) {
            draw_pixel(x1, y1, colour);
        }
    }
}

void draw_rectangle_border(int32_t x, int32_t y, int32_t width, int32_t height, uint32_t colour) {
    for (int32_t x1 = x; x1 < x + width; x1++) {
        draw_pixel(x1, y, colour);
        draw_pixel(x1, y + height - 1, colour);
    }

    for (int32_t y1 = y; y1 < y + height; y1++) {
        draw_pixel(x, y1, colour);
        draw_pixel(x + width - 1, y1, colour);
    }
}

void draw_integer(int32_t number, int32_t x, int32_t y, uint32_t colour, int32_t size) {
    char buffer[8];

    snprintf(buffer, 8, "%d", number);

    draw_string(buffer, x, y, colour, size);
}

void draw_string(char* buffer, int32_t x, int32_t y, uint32_t colour, int32_t size) {
    for (; *buffer != '\0'; buffer++) {
        uint32_t char_font = font[(size_t)*buffer];

        for (int32_t char_y = 0; char_y < 5; char_y++) {
            for (int32_t char_x = 0; char_x < 5; char_x++) {
                if (char_font & 1) {
                    int32_t x1 = x + char_x * size;
                    int32_t y1 = y + char_y * size;

                    for (int32_t b = 0; b < size; b++) {
                        for (int32_t a = 0; a < size; a++) {
                            draw_pixel(x1 + a, y1 + b, colour);
                        }
                    }
                }

                char_font >>= 1;
            }
        }

        x += 5 * size + 1;
    }
}

void draw_texture(const TextureTile* texture, int32_t x, int32_t y, int32_t width, int32_t height) {
    float width_ratio = (float)texture->width / (float)width;
    float height_ratio = (float)texture->height / (float)height;

    for (int32_t y1 = 0; y1 < height; y1++) {
        for (int32_t x1 = 0; x1 < width; x1++) {
            int32_t tempX = (int32_t)((float)x1 * width_ratio);
            int32_t tempY = (int32_t)((float)y1 * height_ratio);

            uint32_t colour = texture->data[tempY * texture->width + tempX];

            draw_pixel(x + x1, y + y1, colour);
        }
    }
}

static inline void draw_pixel(int32_t x, int32_t y, uint32_t colour) {
    if (x >= 0 && x < bitmap.width && y >= 0 && y < bitmap.height) {
        bitmap.data[y * bitmap.width + x] = colour;
    }
}
