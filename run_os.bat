@echo off
REM QEMU_PATH'i sistemine gore guncellemen gerekebilir
SET QEMU="C:\Program Files\qemu\qemu-system-x86_64.exe"

IF NOT EXIST %QEMU% (
    echo QEMU bulunamadi! Lutfen "C:\Program Files\qemu\qemu-system-x86_64.exe" yolunu kontrol et.
    pause
    exit /b
)

REM -hda (Hard Disk) olarak baslatmak Limine icin daha stabildir.
REM -serial stdio sayesinde kernel loglarini bu ekranda gorebilecegiz.
REM -device usb-tablet eklemek laptop/touchpad kullanıcıları için fareyi senkronize eder.
REM -usb parametresi USB kontrolcüsünü aktif eder.
%QEMU% -m 512M -drive file=MyCoolOS.iso,format=raw,media=disk,index=0 -drive file=fat32.img,format=raw,media=disk,index=1 -serial stdio -d guest_errors -usb -device usb-tablet
