@echo off
SET QEMU="C:\Program Files\qemu\qemu-system-x86_64.exe"
IF NOT EXIST %QEMU% (
    echo QEMU bulunamadi!
    pause
    exit /b
)
REM ISO'yu Hard Disk (hda) olarak baslatıyoruz
%QEMU% -hda MyCoolOS.iso -m 256M -serial stdio
