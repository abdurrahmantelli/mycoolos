#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

#define PAGE_SIZE 4096

// Fiziksel Bellek Yöneticisini (PMM) Başlatır
void pmm_init(void);

// 1 Sayfa (4KB) Fiziksel Bellek ayırır ve adresini döndürür
void* pmm_alloc_page(void);

// Ayrılmış olan 1 Sayfa belleği sisteme geri verir
void pmm_free_page(void* page);

#endif
