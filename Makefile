# MyCoolOS Makefile
# Bu Makefile kernel'ı derler ve Limine kullanarak bootable bir ISO oluşturur.

CC = gcc
LD = ld

CFLAGS = -Ikernel -ffreestanding -fno-stack-protector -fno-pic -fno-pie -m64 -march=x86-64 -mno-red-zone -mcmodel=kernel -mgeneral-regs-only
LDFLAGS = -static -nostdlib -no-pie -z max-page-size=0x1000 -Tkernel/linker.ld

# 1. Kernel Derleme
# Tüm C dosyalarını bulup derliyoruz
SRCS = kernel/kernel.c kernel/gdt.c kernel/idt.c kernel/keyboard.c kernel/graphics.c kernel/window.c kernel/mouse.c kernel/pmm.c kernel/thread.c kernel/ata.c kernel/fat32.c kernel/shell.c kernel/string.c
OBJS = $(SRCS:.c=.o)

kernel: $(OBJS)
	@echo "Kernel derleniyor..."
	$(LD) $(LDFLAGS) $(OBJS) -o kernel.elf

# Her .c dosyasını bir .o nesnesi yapar
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# 2. ISO Oluşturma (Garantili Mod)
fat32:
	@echo "FAT32 Ikinci Disk Olusturuluyor..."
	dd if=/dev/zero of=fat32.img bs=1M count=32
	mkfs.fat -F 32 fat32.img
	echo "Merhaba, ben FAT32 Dosya Sistemindeki TEST.TXT icerigiyim! MyCoolOS calisiyor :)" > test.txt
	mcopy -i fat32.img test.txt ::/TEST.TXT
	rm test.txt

iso: kernel fat32
	@echo "ISO oluşturuluyor (Basit ve Garantili Mod)..."
	rm -rf iso_root
	mkdir -p iso_root
	mkdir -p iso_root/boot/limine
	
	# Semua nama fail konfigurasi yang mungkin (Redundant)
	cp limine.conf iso_root/
	cp limine.conf iso_root/limine.cfg
	cp limine.conf iso_root/boot/limine/limine.conf
	cp limine.conf iso_root/boot/limine/limine.cfg
	cp kernel.elf iso_root/
	cp kernel.elf iso_root/boot/kernel.elf
	
	# Limine dosyalarını kopyala
	if [ ! -d limine ]; then \
		git clone https://github.com/limine-bootloader/limine.git --branch=v10.x-binary --depth=1; \
		make -C limine; \
	fi
	cp limine/limine-bios.sys limine/limine-bios-cd.bin limine/limine-uefi-cd.bin iso_root/
	cp limine/limine-bios.sys limine/limine-bios-cd.bin limine/limine-uefi-cd.bin iso_root/boot/limine/
	
	xorriso -as mkisofs -b limine-bios-cd.bin \
		-no-emul-boot -boot-load-size 4 -boot-info-table \
		--efi-boot limine-uefi-cd.bin \
		-efi-boot-part --efi-boot-image --protective-msdos-label \
		iso_root -o MyCoolOS.iso
	
	./limine/limine bios-install MyCoolOS.iso
	@echo "Bitti: MyCoolOS.iso hazır!"

clean:
	rm -rf $(OBJS) kernel.elf iso_root MyCoolOS.iso limine fat32.img
