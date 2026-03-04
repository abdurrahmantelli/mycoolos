#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"

// Donanım Tanımları
void init_gdt(void);
void init_idt(void);
extern volatile uint8_t keyboard_event; // idt.c'deki değişken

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

// Ekranı belirli bir renge boyayan yardımcı fonksiyon
void fill_screen(struct limine_framebuffer *fb, uint32_t color) {
    volatile uint32_t *fb_ptr = fb->address;
    for (size_t y = 0; y < fb->height; y++) {
        for (size_t x = 0; x < fb->width; x++) {
            fb_ptr[y * (fb->pitch / 4) + x] = color;
        }
    }
}

// OS Ana Giriş Noktası
void kmain(void) {
    // Protokol ve Framebuffer kontrolü
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) hcf();
    if (framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) hcf();

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];

    // ** FAZ 1 Tamamlanıyor **
    init_gdt();  // Bellek segmentasyonu
    init_idt();  // Kesme tablosu (Klavye vb.)

    fill_screen(fb, 0x0000FF); // Başlangıçta Mavi ekran (Sistem hazır)

    // Sonsuz döngü: Klavye olaylarını dinle (Kesme tabanlı)
    while(1) {
        if (keyboard_event) {
            fill_screen(fb, 0x00FF00); // Tuşa basıldığında YEŞİL yap (Donanım yanıt verdi!)
            keyboard_event = 0;
        }
    }

    hcf();
}
