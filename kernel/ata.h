#ifndef ATA_H
#define ATA_H

#include <stdint.h>

#include <stdbool.h>

void ata_init(void);
void ata_read_sector(uint8_t drive, uint32_t lba, uint8_t* buffer);
void ata_irq_handler(void);

extern volatile bool ata_isr_fired;
extern volatile uint8_t debug_ata_status;

#endif
