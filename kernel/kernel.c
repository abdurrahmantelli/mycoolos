#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "graphics.h"
#include "window.h"
#include "mouse.h"

// Donanım Tanımları
void init_gdt(void);
void init_idt(void);
extern volatile uint8_t keyboard_event;

// Limine V10+ standardı
__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(0);

__attribute__((used, section(".limine_requests")))
volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] = LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] = LIMINE_REQUESTS_END_MARKER;

static void hcf(void) {
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

// OS Ana Giriş Noktası
void kmain(void) {
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) hcf();
    if (framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) hcf();

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];

    // Donanım Başlatma
    init_gdt();
    init_idt();
    mouse_init(); // Fareyi Başlat

    // Grafik Motoru Başlatma (Faz 2)
    graphics_init(fb);

    struct Window sample_win = {
        .x = 200, .y = 150,
        .width = 300, .height = 200,
        .title = "Terminal - Phase 2 Preview",
        .bg_color = COLOR_BLACK,
        .border_color = 0xC0C0C0 // Gümüş Gri
    };

    bool dragging = false;
    int drag_off_x = 0;
    int drag_off_y = 0;

    // Ana Döngü
    while(1) {
        struct Mouse m = get_mouse_state();

        // Pencere Sürükleme Mantığı (Basit)
        if (m.buttons & 1) { // Sol Tık
            if (!dragging) {
                // Sadece başlık çubuğuna tıklandığında sürükle
                if (m.x >= sample_win.x && m.x <= sample_win.x + sample_win.width &&
                    m.y >= sample_win.y && m.y <= sample_win.y + 20) {
                    dragging = true;
                    drag_off_x = m.x - sample_win.x;
                    drag_off_y = m.y - sample_win.y;
                }
            } else {
                sample_win.x = m.x - drag_off_x;
                sample_win.y = m.y - drag_off_y;
            }
        } else {
            dragging = false;
        }

        // 1. Ekranı Siyah ile temizle
        graphics_clear(0x002040); // Koyu Lacivert Arkaplan

        // 2. Bir "Görev Çubuğu" simülasyonu çiz (Mavi)
        graphics_draw_rect(0, 0, fb->width, 40, COLOR_BLUE);
        graphics_put_string(10, 15, "MyCoolOS v0.1 - GUI Online", COLOR_WHITE);

        // --- MOUSE DEBUG INFO ---
        char mouse_info[64];
        // Basit bir num-to-string simülasyonu (sprintf olmadığı için yerlerini manuel ayarlıyoruz)
        graphics_put_string(fb->width - 250, 15, "Mouse X: ", COLOR_WHITE);
        graphics_put_char(fb->width - 180, 15, (m.x / 100) % 10 + '0', COLOR_YELLOW);
        graphics_put_char(fb->width - 172, 15, (m.x / 10) % 10 + '0', COLOR_YELLOW);
        graphics_put_char(fb->width - 164, 15, m.x % 10 + '0', COLOR_YELLOW);

        graphics_put_string(fb->width - 120, 15, "Y: ", COLOR_WHITE);
        graphics_put_char(fb->width - 100, 15, (m.y / 100) % 10 + '0', COLOR_YELLOW);
        graphics_put_char(fb->width - 92, 15, (m.y / 10) % 10 + '0', COLOR_YELLOW);
        graphics_put_char(fb->width - 84, 15, m.y % 10 + '0', COLOR_YELLOW);

        if (m.buttons & 1) graphics_put_string(fb->width - 50, 15, "L", COLOR_GREEN);
        // -------------------------

        // 3. Örnek Pencereyi Çiz
        window_draw(&sample_win);

        // Klavyeyi simüle etmeye devam edelim
        if (keyboard_event) {
            graphics_put_string(10, 50, "Last Action: Key Pressed!", COLOR_GREEN);
        }

        // Fare imlecini en üste çiz
        graphics_draw_cursor(m.x, m.y);

        // 4. Hazırlanan arka sayfayı ekrana yansıt (Swap)
        graphics_swap_buffers();

        // Fazla CPU tüketmemek için kısa bir hlt (İleride timer ile düzenlenecek)
        __asm__ volatile ("hlt");
    }

    hcf();
}
