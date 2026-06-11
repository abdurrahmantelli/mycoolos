# MyCoolOS 🚀

MyCoolOS, sıfırdan geliştirilen, modern x86-64 mimarisine sahip eğitim amaçlı ve deneysel bir işletim sistemidir. 
Limine bootloader kullanılarak başlatılan bu proje, temel işletim sistemi konseptlerini (bellek yönetimi, dosya sistemleri, kesmeler ve aygıt sürücüleri) anlamak ve pratik olarak uygulamak amacıyla geliştirilmektedir.

## 🌟 Neler Yaptık? (Mevcut Durum)

Şu ana kadar projemizde şu özellikleri başarıyla entegre ettik:

*   **Kesme Tabanlı (Interrupt-Driven) ATA Disk Sürücüsü:** Diski okurken işlemciyi (CPU) boş döngülerden kurtarıp asenkron hale getirdik. Fare donmaları ve sistem kilitlenmeleri çözüldü.
*   **FAT32 Dosya Sistemi Entegrasyonu:** Gerçek bir FAT32 imajı üzerinden okuma işlemleri. Çekirdek Root Directory'i tarayıp 8.3 dosya isimlerini çözerek verileri RAM'e alabiliyor.
*   **Klavye Buffering ve İnteraktif Shell:** Circular Buffer (dairesel kuyruk) ile hızlı yazımlarda veri kaybını önleyen klavye sürücüsü. Terminal üzerinden `ls`, `cat` gibi komutlar çalıştırılabiliyor.
*   **Grafik ve Pencere Yöneticisi:** Temel grafik işleme ve render motoru entegrasyonu.
*   **Bellek Yönetimi (PMM):** 4KB'lık sayfalara dayalı Bitmap tabanlı Fiziksel Bellek Yöneticisi. RAM üzerindeki alanların optimizasyonu.

## 🚀 Gelecek Planlarımız (Yol Haritası)

MyCoolOS'un gelişimi için önümüzde heyecan verici hedefler var:

1.  **Sanal Bellek (Virtual Memory & Paging):** 4-Level Page Tables (PML4 -> PDPT -> PD -> PT) yapısına tam geçiş. Uygulamalar için izole sanal adres alanları.
2.  **User Space (Ring 3):** Şu an her şey Ring 0 (Kernel modu) seviyesinde çalışıyor. Kullanıcı uygulamalarını sınırlandırarak (Ring 3) sistem güvenliğini ve kararlılığını artırmak.
3.  **Ağ Sürücüleri (Network):** `e1000` (Intel Network Kartı) sürücüsü yazıp temel TCP/IP yığınını kurmak. Sistemin dış dünyayla (internet) iletişim kurmasını sağlamak.
4.  **DMA Desteği:** Disk ve diğer aygıt veri transferlerini CPU'dan bağımsız hale getirerek genel performansı artırmak.
5.  **Hafif Bir Web Tarayıcı:** Kendi basit HTML ayrıştırıcımızı yazarak, temel seviyede bilgi gösteren yerleşik bir ağ tarayıcısı geliştirmek.

## 🛠️ Nasıl Çalıştırılır?

Projeyi derlemek ve QEMU üzerinde test etmek için:

```bash
make
./run_os.bat 
# Veya FAT32 imajı entegreli disk modunda başlatmak için:
# ./run_os_hda.bat
```

> **Geliştirme Ortamı:** Bu proje C diliyle, Windows/WSL ortamında geliştirilmektedir. Derleme süreçleri Makefile üzerinden yürütülmektedir.
