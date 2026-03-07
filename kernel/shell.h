#ifndef SHELL_H
#define SHELL_H

#include <stdint.h>

void shell_init(void);
void shell_update(void);               // Klavyeyi dinle ve ekrana bas
void shell_draw(int x, int y, int w, int h); // Shell penceresini ciz
void shell_task(void);                 // Kernel thread olarak calisacak

#endif
