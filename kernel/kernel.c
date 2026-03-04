#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "graphics.h"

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

    // Grafik Motoru Başlatma (Faz 2)
    graphics_init(fb);

    // Ana Döngü
    while(1) {
        // 1. Ekranı Siyah ile temizle
        graphics_clear(COLOR_BLACK);

        // 2. Bir "Görev Çubuğu" simülasyonu çiz (Mavi)
        graphics_draw_rect(0, 0, fb->width, 40, COLOR_BLUE);
        graphics_put_string(10, 15, "MyCoolOS v0.1 - Kernel Ready", COLOR_WHITE);

        // 3. Klavye durumuna göre bir kare çiz
        if (keyboard_event) {
            graphics_draw_rect(100, 100, 50, 50, COLOR_GREEN); // Tuşa basılınca YEŞİL kare
            graphics_put_string(160, 115, "Keyboard: Event Detected!", COLOR_GREEN);
        } else {
            graphics_draw_rect(100, 100, 50, 50, COLOR_RED);   // Yoksa KIRMIZI kare
            graphics_put_string(160, 115, "Keyboard: Waiting...", COLOR_WHITE);
        }

        // 4. Hazırlanan arka sayfayı ekrana yansıt (Swap)
        graphics_swap_buffers();

        // Fazla CPU tüketmemek için kısa bir hlt (İleride timer ile düzenlenecek)
        __asm__ volatile ("hlt");
    }

    hcf();
}
