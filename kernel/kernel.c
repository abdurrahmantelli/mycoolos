#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include "limine.h"
#include "graphics.h"
#include "window.h"
#include "mouse.h"
#include "pmm.h"
#include "thread.h"
#include "io.h"
#include "ata.h"
#include "fat32.h"
#include "shell.h"

// Donanım Tanımları
void init_gdt(void);
void init_idt(void);
extern volatile uint8_t keyboard_event;

// Limine V10+ standardı
__attribute__((used, section(".limine_requests")))
LIMINE_BASE_REVISION(0)

__attribute__((used, section(".limine_requests")))
volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
volatile struct limine_smp_request smp_request = {
    .id = LIMINE_SMP_REQUEST,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
LIMINE_REQUESTS_START_MARKER

__attribute__((used, section(".limine_requests_end")))
LIMINE_REQUESTS_END_MARKER

static void hcf(void) {
    for (;;) {
        __asm__ volatile ("hlt");
    }
}

volatile uint32_t task_A_counter = 0;
volatile uint32_t task_B_counter = 0;

void my_task_A(void) {
    while(1) {
        task_A_counter++;
    }
}

void smp_task_A_wrapper(struct limine_smp_info *info) {
    (void)info;
    my_task_A();
}

void my_task_B(void) {
    while(1) {
        task_B_counter++;
    }
}

void smp_task_B_wrapper(struct limine_smp_info *info) {
    (void)info;
    my_task_B();
}

// No disk test task needed, replaced by shell_task

void draw_number(int col, int row, uint32_t num) {
    char buf[16];
    int i = 0;
    if (num == 0) { buf[i++] = '0'; }
    while (num > 0) {
        buf[i++] = (num % 10) + '0';
        num /= 10;
    }
    // Ters çevir
    for (int j = 0; j < i / 2; j++) {
        char t = buf[j];
        buf[j] = buf[i - 1 - j];
        buf[i - 1 - j] = t;
    }
    buf[i] = '\0';
    graphics_put_string(col, row, buf, COLOR_YELLOW);
}

void init_pit(void) {
    uint32_t divisor = 1193180 / 1000; // 1000 Hz (1 ms)
    outb(0x43, 0x36);
    outb(0x40, (uint8_t)(divisor & 0xFF));
    outb(0x40, (uint8_t)((divisor >> 8) & 0xFF));
}

// OS Ana Giriş Noktası
void kmain(void) {
    if (!LIMINE_BASE_REVISION_SUPPORTED) hcf();
    if (framebuffer_request.response == NULL || framebuffer_request.response->framebuffer_count < 1) hcf();

    struct limine_framebuffer *fb = framebuffer_request.response->framebuffers[0];

    // Donanım Başlatma
    init_gdt();
    init_idt();
    mouse_init(); // Fareyi Başlat
    
    // Faz 3: Bellek Başlatma
    pmm_init();
    
    // Hafıza Testi (Konsola basamayız ama pointer alabiliriz)
    void* test_page1 = pmm_alloc_page();
    void* test_page2 = pmm_alloc_page();
    pmm_free_page(test_page1);
    void* test_page3 = pmm_alloc_page(); // Muhtemelen test_page1 ile aynı adresi verecek!

    // Timer Hızını Ayarla (1000 FPS / Milisaniye)
    init_pit();

    // Faz 3: Görev Başlatma ve SMP Dağıtımı
    thread_init();

    if (smp_request.response != NULL && smp_request.response->cpu_count > 1) {
        // SMP (Çoklu Çekirdek) Kullanılabilir! Görevleri fiziksel çekirdeklere dağıt
        uint64_t core_count = smp_request.response->cpu_count;
        
        if (core_count > 1) {
            smp_request.response->cpus[1]->goto_address = smp_task_A_wrapper;
        }
        if (core_count > 2) {
            smp_request.response->cpus[2]->goto_address = smp_task_B_wrapper;
        } else if (core_count == 2) {
            // Sadece 2 çekirdek varsa B'yi preemptive thread olarak ana çekirdekte çalıştır
            thread_create(my_task_B);
        }
    } else {
        // SMP desteklenmiyorsa (tek çekirdek), hepsini ana çekirdekte Scheduler ile çalıştır (Round-Robin)
        thread_create(my_task_A);
        thread_create(my_task_B);
    }
    
    // ATA'yı başlat ve okuma görevini Scheduler'a ver
    ata_init();
    thread_create(shell_task);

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
        
        // Görev Yöneticisi Çıktısı (Faz 3 Test)
        graphics_put_string(250, 15, "A: ", COLOR_WHITE);
        draw_number(270, 15, task_A_counter / 1000); // Ekrana daha yavaş göstermek için bölebiliriz
        
        graphics_put_string(350, 15, "B: ", COLOR_WHITE);
        draw_number(370, 15, task_B_counter / 1000);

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

        // 2b. Shell Penceresini Çiz (Faz 5)
        shell_draw(50, 100, 600, 400);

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

        // CPU'nun %100 kullanılmasını (ve QEMU'da farenin çıldırmasını) önlemek için
        // CPU'yu bir sonraki kesmeye (interrupt) kadar dinlendir.
        // Zamanlayıcı (PIT) 1000Hz hızında çalıştığı için en fazla 1 milisaniye uyuyacaktır.
        __asm__ volatile ("hlt");
    }

    hcf();
}
