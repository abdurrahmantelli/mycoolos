#include "pmm.h"
#include "limine.h"

// Limine'den Fiziksel Bellek Haritasını İstiyoruz
__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST,
    .revision = 0
};

// Limine'den "Higher Half Direct Map" Istiyoruz (Bellege dogrudan erismek icin offset)
__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST,
    .revision = 0
};

static uint8_t* pmm_bitmap = NULL;
static size_t pmm_bitmap_size = 0;   // Byte cinsinden
static size_t pmm_total_pages = 0;   // Toplam sayfa sayısı
static size_t pmm_free_pages = 0;    // Boşta olan sayfa sayısı
static uint64_t highest_address = 0; // Bulunan en yüksek fiziksel adres
uint64_t hhdm_offset_val = 0; // HHDM Offset Global

// Bitmap Yardımcı Fonksiyonları
static inline void bitmap_set(size_t bit) {
    pmm_bitmap[bit / 8] |= (1 << (bit % 8)); // 1 yap (Dolu)
}

static inline void bitmap_clear(size_t bit) {
    pmm_bitmap[bit / 8] &= ~(1 << (bit % 8)); // 0 yap (Boş)
}

static inline bool bitmap_test(size_t bit) {
    return (pmm_bitmap[bit / 8] & (1 << (bit % 8))) != 0; // Dolu mu?
}

// 1. Fiziksel belleği haritalandır
void pmm_init(void) {
    if (memmap_request.response == NULL || hhdm_request.response == NULL) {
        return; // Hata! Bellek haritası alınamadı
    }

    struct limine_memmap_response *mmap = memmap_request.response;
    uint64_t hhdm_offset = hhdm_request.response->offset; // Sanal bellek için Kernel ofseti
    hhdm_offset_val = hhdm_offset;

    // 1. En yüksek hafıza adresini bulalım (Tüm RAM'i tarayıp kapasite hesaplamak için)
    for (size_t i = 0; i < mmap->entry_count; i++) {
        struct limine_memmap_entry *entry = mmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE || entry->type == LIMINE_MEMMAP_RESERVED ||
            entry->type == LIMINE_MEMMAP_BOOTLOADER_RECLAIMABLE) {
            
            uint64_t top = entry->base + entry->length;
            if (top > highest_address) {
                highest_address = top;
            }
        }
    }

    // Bitmap dizimizin kaç byte yer kaplayacağını hesaplıyoruz
    pmm_total_pages = highest_address / PAGE_SIZE;
    pmm_bitmap_size = pmm_total_pages / 8; 
    if (pmm_total_pages % 8 != 0) pmm_bitmap_size++; // Artık bitler için son byte

    // 2. Bitmap dizisini RAM'de nereye koyacağız? İlk bulduğumuz devasa boşluğa!
    for (size_t i = 0; i < mmap->entry_count; i++) {
        struct limine_memmap_entry *entry = mmap->entries[i];
        if (entry->type == LIMINE_MEMMAP_USABLE && entry->length >= pmm_bitmap_size) {
            
            // Bitmap'e HHDM offset üzerinden erişeceğiz (böylece Kernel okuyup yazabilir)
            pmm_bitmap = (uint8_t *)(entry->base + hhdm_offset);
            
            // Başlangıçta güvenli olması için her yeri DOLU (1) işaretle
            for (size_t j = 0; j < pmm_bitmap_size; j++) {
                pmm_bitmap[j] = 0xFF;
            }
            break;
        }
    }

    // 3. Artık gerçekten BOŞ olan bellek bölgelerini bitmap'te 0 (BOŞ) yapalım
    for (size_t i = 0; i < mmap->entry_count; i++) {
        struct limine_memmap_entry *entry = mmap->entries[i];
        
        if (entry->type == LIMINE_MEMMAP_USABLE) {
            for (uint64_t addr = entry->base; addr < entry->base + entry->length; addr += PAGE_SIZE) {
                // Eğer bu bellek bölgesi, bizim pmm_bitmap dizimizin kendi üstüne denk geliyorsa BOŞALTMA! (Yoksa kendi kendine ezer)
                if (addr >= ((uint64_t)pmm_bitmap - hhdm_offset) && 
                    addr < ((uint64_t)pmm_bitmap - hhdm_offset) + pmm_bitmap_size) {
                    continue; // Bitmap'in kendisini dolu bırak
                }

                bitmap_clear(addr / PAGE_SIZE);
                pmm_free_pages++;
            }
        }
    }
}

// 2. 4KB (Bir Sayfa) fiziksel olarak ayır
void* pmm_alloc_page(void) {
    for (size_t i = 0; i < pmm_total_pages; i++) {
        if (!bitmap_test(i)) { // Şayet boşsa
            bitmap_set(i);   // Dolu olarak işaretle
            pmm_free_pages--;
            return (void *)((i * PAGE_SIZE) + hhdm_offset_val); // Tahsis edilen sanal adresi geri dön
        }
    }
    return NULL; // Bellek bitmiş!
}

// 3. İşi biten sayfayı geri iade et
void pmm_free_page(void* page) {
    size_t bit = ((uint64_t)page - hhdm_offset_val) / PAGE_SIZE;
    if (bitmap_test(bit)) {
        bitmap_clear(bit); // Boş olara işaretle
        pmm_free_pages++;
    }
}
