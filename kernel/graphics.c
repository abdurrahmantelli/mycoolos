#include "graphics.h"
#include "font.h"

// Şimdilik sistemimizi 1024x768 çözünürlük ile sınırlayalım (Hafıza limitleri için)
#define MAX_WIDTH 1024
#define MAX_HEIGHT 768

static struct limine_framebuffer *main_fb;
static uint32_t back_buffer[MAX_WIDTH * MAX_HEIGHT];

// Grafik Motorunu Başlat
void graphics_init(struct limine_framebuffer *fb) {
    main_fb = fb;
}

// Tüm ekranı tek bir renkle temizle
void graphics_clear(uint32_t color) {
    for (int i = 0; i < MAX_WIDTH * MAX_HEIGHT; i++) {
        back_buffer[i] = color;
    }
}

// Hafızadaki arka sayfaya (Back Buffer) bir piksel çiz
void graphics_put_pixel(int x, int y, uint32_t color) {
    // Ekran sınırları dışına çıkmayı engelle (Sistem çökmemesi için kritik!)
    if (x < 0 || x >= main_fb->width || y < 0 || y >= main_fb->height || x >= MAX_WIDTH || y >= MAX_HEIGHT) {
        return;
    }
    back_buffer[y * MAX_WIDTH + x] = color;
}

// Dikdörtgen çizme (Pencerelerin temeli)
void graphics_draw_rect(int x, int y, int w, int h, uint32_t color) {
    for (int i = 0; i < h; i++) {
        for (int j = 0; j < w; j++) {
            graphics_put_pixel(x + j, y + i, color);
        }
    }
}

// Tek bir karakter çiz (8x8 font kullanarak)
void graphics_put_char(int x, int y, char c, uint32_t color) {
    if (c > 127) return;
    
    for (int i = 0; i < 8; i++) {
        for (int j = 0; j < 8; j++) {
            if (font_8x8[(int)c][i] & (1 << (7 - j))) {
                graphics_put_pixel(x + j, y + i, color);
            }
        }
    }
}

// Bir metin (string) çiz
void graphics_put_string(int x, int y, const char *str, uint32_t color) {
    while (*str) {
        graphics_put_char(x, y, *str, color);
        x += 8; // Bir sonraki karakter için 8 piksel yana kay
        str++;
    }
}

// Fare imlecini çiz (Basit bir ok/üçgen)
void graphics_draw_cursor(int x, int y) {
    for (int i = 0; i < 10; i++) {
        for (int j = 0; j < i; j++) {
            graphics_put_pixel(x + j, y + i, COLOR_WHITE);
        }
    }
}

// ARKA SAYFAYI EKRANA BAS (Double Buffering'in Kalbi)
void graphics_swap_buffers() {
    uint32_t *fb_ptr = (uint32_t *)main_fb->address;
    int pitch_offset = main_fb->pitch / 4; // Satır başı atlama miktarı

    for (size_t y = 0; y < main_fb->height && y < MAX_HEIGHT; y++) {
        for (size_t x = 0; x < main_fb->width && x < MAX_WIDTH; x++) {
            fb_ptr[y * pitch_offset + x] = back_buffer[y * MAX_WIDTH + x];
        }
    }
}
