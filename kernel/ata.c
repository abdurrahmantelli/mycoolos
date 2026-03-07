#include "ata.h"
#include "io.h"
#include "thread.h"
#include <stddef.h>

// ATA portları
#define ATA_DATA         0x1F0
#define ATA_ERROR        0x1F1 // read
#define ATA_FEATURES     0x1F1 // write
#define ATA_SECTOR_COUNT 0x1F2
#define ATA_LBA_LO       0x1F3
#define ATA_LBA_MID      0x1F4
#define ATA_LBA_HI       0x1F5
#define ATA_DRIVE_HEAD   0x1F6
#define ATA_STATUS       0x1F7 // read
#define ATA_COMMAND      0x1F7 // write
#define ATA_DCR          0x3F6 // Device Control Register (Alternate Status)

#define ATA_CMD_READ_PIO 0x20

static volatile int ata_waiting_thread_id = -1;
static uint8_t* ata_read_buffer = NULL;

void ata_init(void) {
    // 0xA0 = Master Drive
    outb(ATA_DRIVE_HEAD, 0xA0); 
    // ATA kesmelerini (Interrupts) diskin kendi uzerinde de aktif et! (nIEN = 0)
    outb(ATA_DCR, 0x00);
}

volatile bool ata_isr_fired = false;
volatile uint8_t debug_ata_status = 0;

void ata_read_sector(uint8_t drive, uint32_t lba, uint8_t* buffer) {
    // 1. KESMELERİ DURDUR (Race Condition Engellemesi)
    __asm__ volatile("cli");
    
    ata_waiting_thread_id = thread_get_current();
    ata_read_buffer = buffer;
    
    uint8_t drive_sel = (drive == 0) ? 0xE0 : 0xF0;

    // 2. LBA ve Komutları Portlara Yaz
    outb(ATA_DRIVE_HEAD, drive_sel | ((lba >> 24) & 0x0F)); 
    outb(ATA_FEATURES, 0x00);
    outb(ATA_SECTOR_COUNT, 1);                         
    outb(ATA_LBA_LO, (uint8_t)lba);
    outb(ATA_LBA_MID, (uint8_t)(lba >> 8));
    outb(ATA_LBA_HI, (uint8_t)(lba >> 16));
    
    // 3. İşi başlattık. Donanım veriyi hazırlarken Thread Blocked durumuna geçsin
    thread_block();
    
    // 4. Okuma komutunu gönder
    outb(ATA_COMMAND, ATA_CMD_READ_PIO);
    
    // 5. KESMELERİ AÇ VE İŞLEMCİYİ HEMEN DEVRET
    __asm__ volatile("sti");
    thread_yield();
    
    // --- ISR bittikten ve bizi uyandırdıktan sonra kod buraya döner ---
}

void ata_irq_handler(void) {
    ata_isr_fired = true;
    
    // Diskin durumunu oku (Bu aynı zamanda kesmeyi de donanımsal olarak onaylar/temizler)
    uint8_t status = inb(ATA_STATUS);
    debug_ata_status = status;
    
    // DRQ (Data Request Ready) bitini kontrol et
    if (ata_waiting_thread_id != -1 && ata_read_buffer != NULL) {
        if (status & 0x08) {
            // Veriler hazır! Porttan RAM'e 512 bayt çek
            for (int i = 0; i < 256; i++) { 
                uint16_t word = inw(ATA_DATA);
                ata_read_buffer[i * 2] = (uint8_t)(word & 0xFF);
                ata_read_buffer[i * 2 + 1] = (uint8_t)(word >> 8);
            }
        }
        
        // Veriyi alsak da hata olsa da diski bekleyen thread'i tekrar ayağa kaldır ki sistem donmasın!
        thread_unblock(ata_waiting_thread_id);
        
        // Bekleme durumunu sıfırla
        ata_waiting_thread_id = -1;
        ata_read_buffer = NULL;
    }
}
