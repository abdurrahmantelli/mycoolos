#include <stdint.h>
#include "io.h"
#include "limine.h"

struct idt_entry {
    uint16_t offset_low;
    uint16_t selector;
    uint8_t  ist;
    uint8_t  types_attr;
    uint16_t offset_mid;
    uint32_t offset_high;
    uint32_t zero;
} __attribute__((packed));

struct idt_ptr {
    uint16_t limit;
    uint64_t base;
} __attribute__((packed));

struct idt_entry idt[256] __attribute__((aligned(16)));
struct idt_ptr idt_p;

volatile uint8_t keyboard_event = 0;
extern struct limine_framebuffer_request framebuffer_request;
extern void timer_isr(void);

void idt_set_gate(uint8_t num, uint64_t base, uint16_t sel, uint8_t flags);
// Grafik motorundan ekran temizleme fonksiyonu
void graphics_clear(uint32_t color);
void graphics_swap_buffers(void);

// --- HATA YAKALAYICILAR (IMZALARI DÜZELTİLDİ) ---

__attribute__((interrupt))
void general_exception_handler(void* frame) {
    graphics_clear(0xFF0000); // KIRMIZI
    graphics_swap_buffers();
    for(;;);
}

__attribute__((interrupt))
void double_fault_handler(void* frame, unsigned long error_code) {
    graphics_clear(0x000000); // SİYAH: Double Fault
    graphics_swap_buffers();
    for(;;);
}

__attribute__((interrupt))
void gpf_handler(void* frame, unsigned long error_code) {
    graphics_clear(0x800080); // MOR: GPF
    graphics_swap_buffers();
    for(;;);
}

__attribute__((interrupt))
void page_fault_handler(void* frame, unsigned long error_code) {
    graphics_clear(0xFFA500); // TURUNCU: Page Fault
    graphics_swap_buffers();
    for(;;);
}

extern void keyboard_handler(void);

__attribute__((interrupt))
void keyboard_isr(void* frame) {
    keyboard_handler();
    outb(0x20, 0x20); // Master EOI
}

void idt_set_gate(uint8_t num, uint64_t base, uint16_t sel, uint8_t flags) {
    idt[num].offset_low  = (base & 0xFFFF);
    idt[num].offset_mid  = (base >> 16) & 0xFFFF;
    idt[num].offset_high = (base >> 32) & 0xFFFFFFFF;
    idt[num].selector    = sel;
    idt[num].ist         = 0;
    idt[num].types_attr  = flags;
    idt[num].zero        = 0;
}

// Mouse ISR Declaration
void mouse_handler(void);

__attribute__((interrupt))
void mouse_isr(void* frame) {
    mouse_handler();
    outb(0x20, 0x20); // Master EOI
    outb(0xA0, 0x20); // Slave EOI (IRQ12 slave üzerindedir!)
}

extern void ata_irq_handler(void);

__attribute__((interrupt))
void ata_isr(void* frame) {
    ata_irq_handler();
    outb(0x20, 0x20); // Master EOI
    outb(0xA0, 0x20); // Slave EOI 
}

void pic_remap() {
    outb(0x20, 0x11);
    outb(0xA0, 0x11);
    outb(0x21, 0x20); // Master offset 32
    outb(0xA1, 0x28); // Slave offset 40
    outb(0x21, 0x04);
    outb(0xA1, 0x02);
    outb(0x21, 0x01);
    outb(0xA1, 0x01);
    
    // Maskeler: Klavye (IRQ1), Timer (IRQ0), Fare (IRQ12) ve ATA PIO (IRQ14) açık olsun
    // Master: ~(0x01 | 0x02 | 0x04) = 0xF8
    // Slave: ~(0x10 | 0x40) = ~0x50 = 0xAF (IRQ12 ve IRQ14)
    outb(0x21, 0xF8); 
    outb(0xA1, 0xAF);
}

void init_idt() {
    idt_p.limit = (sizeof(struct idt_entry) * 256) - 1;
    idt_p.base  = (uint64_t)&idt;

    // Tüm girdileri doldur (İmzası hatasız olan normal handler ile)
    for(int i = 0; i < 256; i++) {
        idt_set_gate(i, (uint64_t)general_exception_handler, 0x08, 0x8E);
    }

    // Özel imzalı (Error Code alan) hatalar
    idt_set_gate(8, (uint64_t)double_fault_handler, 0x08, 0x8E);
    idt_set_gate(13, (uint64_t)gpf_handler, 0x08, 0x8E);
    idt_set_gate(14, (uint64_t)page_fault_handler, 0x08, 0x8E);
    
    pic_remap();
    // Timer IRQ0 -> IDT 32
    idt_set_gate(32, (uint64_t)timer_isr, 0x08, 0x8E);
    // Klavye IRQ1 -> IDT 33
    idt_set_gate(33, (uint64_t)keyboard_isr, 0x08, 0x8E);
    // Fare IRQ12 -> IDT 44
    idt_set_gate(44, (uint64_t)mouse_isr, 0x08, 0x8E);
    // ATA Diski IRQ14 -> IDT 46
    idt_set_gate(46, (uint64_t)ata_isr, 0x08, 0x8E);

    __asm__ volatile("lidt %0" : : "m"(idt_p));
    __asm__ volatile("sti");
}
