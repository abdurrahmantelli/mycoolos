#include "io.h"
#include <stdint.h>

// Basit bir US QWERTY klavye haritası (Scan code set 1)
static const char kbd_us[128] = {
    0,  27, '1', '2', '3', '4', '5', '6', '7', '8', '9', '0', '-', '=', '\b',
    '\t', 'q', 'w', 'e', 'r', 't', 'y', 'u', 'i', 'o', 'p', '[', ']', '\n',
    0, 'a', 's', 'd', 'f', 'g', 'h', 'j', 'k', 'l', ';', '\'', '`', 0, '\\',
    'z', 'x', 'c', 'v', 'b', 'n', 'm', ',', '.', '/', 0, '*', 0, ' '
};

// Klavyeden bir tuş basılıp basılmadığını kontrol eden fonksiyon
char keyboard_get_key() {
    uint8_t scancode;
    
    // Klavyeden veri gelip gelmediğini kontrol et (Port 0x64)
    if (inb(0x64) & 1) {
        scancode = inb(0x60); // Gelen veriyi (scan code) oku
        
        // Eğer en yüksek bit 0 ise tuş "basılmıştır" (break code değilse)
        if (scancode < 128) {
            return kbd_us[scancode];
        }
    }
    return 0; // Tuş yoksa 0 döndür
}
