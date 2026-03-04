#ifndef WINDOW_H
#define WINDOW_H

#include <stdint.h>

struct Window {
    int x, y;
    int width, height;
    const char *title;
    uint32_t bg_color;
    uint32_t border_color;
};

void window_draw(struct Window *win);

#endif
