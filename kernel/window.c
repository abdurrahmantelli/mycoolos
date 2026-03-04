#include "window.h"
#include "graphics.h"

void window_draw(struct Window *win) {
    // 1. Dış Çerçeve (Border)
    graphics_draw_rect(win->x, win->y, win->width, win->height, win->border_color);
    
    // 2. Başlık Çubuğu (Title Bar) - 20 piksel yükseklik
    graphics_draw_rect(win->x + 2, win->y + 2, win->width - 4, 18, 0x000080); // Koyu Mavi
    graphics_put_string(win->x + 5, win->y + 5, win->title, 0xFFFFFF); // Beyaz Yazı
    
    // 3. İç Alan (Content Area)
    graphics_draw_rect(win->x + 2, win->y + 20, win->width - 4, win->height - 22, win->bg_color);
}
