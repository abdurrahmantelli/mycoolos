#ifndef GRAPHICS_H
#define GRAPHICS_H

#include <stdint.h>
#include <stddef.h>
#include "limine.h"

// Renk tanımları (A-R-G-B formatı)
#define COLOR_BLACK  0x000000
#define COLOR_WHITE  0xFFFFFF
#define COLOR_RED    0xFF0000
#define COLOR_GREEN  0x00FF00
#define COLOR_BLUE   0x0000FF
#define COLOR_YELLOW 0xFFFF00

// Grafik motoru için ana yapı
void graphics_init(struct limine_framebuffer *fb);
void graphics_clear(uint32_t color);
void graphics_put_pixel(int x, int y, uint32_t color);
void graphics_draw_rect(int x, int y, int w, int h, uint32_t color);
void graphics_put_char(int x, int y, char c, uint32_t color);
void graphics_put_string(int x, int y, const char *str, uint32_t color);
void graphics_draw_cursor(int x, int y);
void graphics_swap_buffers(void);

#endif
