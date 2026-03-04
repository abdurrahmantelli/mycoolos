#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"

// GDT ve Klavye tanımları (Dışarıdan gelecek)
void init_gdt(void);
// void init_keyboard(void); // Şimdilik basitleştirelim

// Limine V10+ standardı (Dizi olarak tanımlanır)
__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(0);

__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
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
    // Protokol kontrolü
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) {
        hcf();
    }

    // Framebuffer kontrolü
    if (framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) {
        hcf();
    }

    // GDT Başlatma (Segmentasyon ayarlarını yapıyoruz)
    init_gdt();

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];
    volatile uint32_t *fb_ptr = fb->address;

    // TÜM EKRANI HOT PINK YAPALIM! (İşte GUI Çalışıyor!)
    for (size_t y = 0; y < fb->height; y++) {
        for (size_t x = 0; x < fb->width; x++) {
            fb_ptr[y * (fb->pitch / 4) + x] = 0xFF69B4;
        }
    }

    hcf();
}
