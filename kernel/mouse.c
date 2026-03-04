#include "mouse.h"
#include "io.h"

static struct Mouse mouse_state = {400, 300, 0};
static uint8_t mouse_cycle = 0;
static int8_t mouse_packet[3];

// PS/2 Controller'ın hazır olmasını bekle
void mouse_wait(uint8_t type) {
    uint32_t timeout = 100000;
    while (timeout--) {
        if (type == 0) { // Read
            if (inb(0x64) & 1) return;
        } else { // Write
            if (!(inb(0x64) & 2)) return;
        }
    }
}

// Fareye komut gönder
void mouse_write(uint8_t data) {
    mouse_wait(1);
    outb(0x64, 0xD4); // Fareye veri gönderileceğini bildir
    mouse_wait(1);
    outb(0x60, data);
}

// Fareyi başlat
void mouse_init() {
    uint8_t status;

    // 1. Fareyi etkinleştir (Enable Mouse)
    mouse_wait(1);
    outb(0x64, 0xA8);

    // 2. Mevcut durumu (Command Byte) oku
    mouse_wait(1);
    outb(0x64, 0x20);
    mouse_wait(0);
    status = inb(0x60) | 2; // Bit 1 = Mouse Interrupt enable

    // 3. Yeni durumu yaz
    mouse_wait(1);
    outb(0x64, 0x60);
    mouse_wait(1);
    outb(0x60, status);

    // 4. Varsayılanları yükle
    mouse_write(0xF6);
    mouse_wait(0);
    inb(0x60); // ACK oku

    // 5. Veri akışını başlat (Data Reporting)
    mouse_write(0xF4);
    mouse_wait(0);
    inb(0x60); // ACK oku
}

// Fare verilerini işleyen Interrupt Handler
void mouse_handler() {
    uint8_t status = inb(0x64);
    if (!(status & 0x01) || !(status & 0x20)) return; // Veri yoksa veya klavye verisiyse çık

    uint8_t data = inb(0x60);
    
    // Senkronizasyon kontrolü: İlk paketin 3. biti her zaman 1 olmalıdır.
    if (mouse_cycle == 0 && !(data & 0x08)) return;

    mouse_packet[mouse_cycle++] = data;

    if (mouse_cycle == 3) {
        mouse_cycle = 0;

        // Buton durumları
        mouse_state.buttons = mouse_packet[0] & 0x07;

        // X ve Y Hareketleri (İşaretli sayılar)
        if (!(mouse_packet[0] & 0x40) && !(mouse_packet[0] & 0x80)) { // Overflow kontrolü
            mouse_state.x += mouse_packet[1];
            mouse_state.y -= mouse_packet[2]; // Fare koordinatları y ekseninde terstir
        }

        // Ekran sınırları kontrolü (Cursor'ın dışarı kaçmaması için)
        if (mouse_state.x < 0) mouse_state.x = 0;
        if (mouse_state.y < 0) mouse_state.y = 0;
        if (mouse_state.x > 1023) mouse_state.x = 1023;
        if (mouse_state.y > 767) mouse_state.y = 767;
    }
}

struct Mouse get_mouse_state() {
    return mouse_state;
}
