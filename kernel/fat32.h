#ifndef FAT32_H
#define FAT32_H

#include <stdint.h>
#include <stdbool.h>

void fat32_init(void);
void fat32_list_files(char* out_buf);
void fat32_read_file(const char* name, char* out_buf);
void fat32_test(void);

#endif
