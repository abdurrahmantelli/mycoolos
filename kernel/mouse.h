#ifndef MOUSE_H
#define MOUSE_H

#include <stdint.h>

struct Mouse {
    int x, y;
    uint8_t buttons;
};

void mouse_init(void);
void mouse_handler(void);
struct Mouse get_mouse_state(void);

#endif
