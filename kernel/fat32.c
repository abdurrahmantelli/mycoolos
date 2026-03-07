#include "fat32.h"
#include "ata.h"
#include <stddef.h>

uint8_t fat_boot_buffer[512] = {0};
uint8_t fat_root_buffer[512] = {0};
uint8_t fat_file_buffer[512] = {0};

char test_txt_content[512] = {0};
volatile bool fat32_tested = false;

struct fat32_boot_sector {
    uint8_t jump[3];
    char oem_name[8];
    uint16_t bytes_per_sector;
    uint8_t sectors_per_cluster;
    uint16_t reserved_sectors;
    uint8_t fat_count;
    uint16_t root_dir_entries;
    uint16_t total_sectors_16;
    uint8_t media_descriptor;
    uint16_t sectors_per_fat_16;
    uint16_t sectors_per_track;
    uint16_t heads;
    uint32_t hidden_sectors;
    uint32_t total_sectors_32;
    // FAT32 Extended
    uint32_t sectors_per_fat_32;
    uint16_t ext_flags;
    uint16_t fs_version;
    uint32_t root_cluster;
    uint16_t fs_info_sector;
    uint16_t backup_boot_sector;
} __attribute__((packed));

// Internals
static uint32_t g_fat_start_sector;
static uint32_t g_root_dir_sector;
static uint32_t g_sectors_per_cluster;

void fat32_init(void) {
    uint8_t drive = 1;
    ata_read_sector(drive, 0, fat_boot_buffer);
    struct fat32_boot_sector* bs = (struct fat32_boot_sector*)fat_boot_buffer;
    
    g_sectors_per_cluster = bs->sectors_per_cluster;
    g_fat_start_sector = bs->reserved_sectors;
    g_root_dir_sector = g_fat_start_sector + (bs->fat_count * bs->sectors_per_fat_32);
}

void fat32_list_files(char* out_buf) {
    uint8_t drive = 1;
    ata_read_sector(drive, g_root_dir_sector, fat_root_buffer);
    
    int offset = 0;
    for (int i = 0; i < 512; i += 32) {
        if (fat_root_buffer[i] == 0x00) break;
        if (fat_root_buffer[i] == 0xE5) continue;
        if (fat_root_buffer[i+11] & 0x10 || fat_root_buffer[i+11] & 0x08) continue; 

        for(int j=0; j<8; j++) {
            if(fat_root_buffer[i+j] != ' ') out_buf[offset++] = fat_root_buffer[i+j];
        }
        out_buf[offset++] = '.';
        for(int j=8; j<11; j++) {
            if(fat_root_buffer[i+j] != ' ') out_buf[offset++] = fat_root_buffer[i+j];
        }
        out_buf[offset++] = ' ';
    }
    out_buf[offset] = '\0';
}

void fat32_read_file(const char* name, char* out_buf) {
    uint8_t drive = 1;
    ata_read_sector(drive, g_root_dir_sector, fat_root_buffer);
    
    for (int i = 0; i < 512; i += 32) {
        if (fat_root_buffer[i] == 0x00) break;
        
        bool match = true;
        for(int j=0; j<8; j++) {
            if(name[j] == '.' || name[j] == 0) {
                 for(int k=j; k<8; k++) if(fat_root_buffer[i+k] != ' ') match = false;
                 break;
            }
            if(fat_root_buffer[i+j] != name[j]) { match = false; break; }
        }
        if(match) {
            int name_idx = 0;
            while(name[name_idx] != '.' && name[name_idx] != 0) name_idx++;
            if(name[name_idx] == '.') name_idx++;
            
            for(int j=0; j<3; j++) {
                if(name[name_idx+j] == 0) {
                    for(int k=j; k<3; k++) if(fat_root_buffer[i+8+k] != ' ') match = false;
                    break;
                }
                if(fat_root_buffer[i+8+j] != name[name_idx+j]) { match = false; break; }
            }
        }

        if(match) {
            uint16_t cluster_hi = *(uint16_t*)(fat_root_buffer + i + 20);
            uint16_t cluster_lo = *(uint16_t*)(fat_root_buffer + i + 26);
            uint32_t cluster = ((uint32_t)cluster_hi << 16) | cluster_lo;
            uint32_t first_lba_of_file = g_root_dir_sector + (cluster - 2) * g_sectors_per_cluster;
            
            ata_read_sector(drive, first_lba_of_file, (uint8_t*)out_buf);
            return;
        }
    }
}

void fat32_test(void) {
    fat32_init();
    fat32_read_file("TEST.TXT", test_txt_content);
    fat32_tested = true;
}
