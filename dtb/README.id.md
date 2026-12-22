# Device Tree Blobs (DTB) untuk TV Box Amlogic

Direktori ini menyediakan berkas Device Tree Blob biner (`.dtb`) dan berkas sumber (`.dts`) yang telah dikompilasi serta teruji secara fisik untuk mengatasi *hardware quirks* pada TV Box berbasis Amlogic yang menjalankan Linux / Armbian.

---

## 1. Varian DTB ZTE ZXV10 B860H V5

| Varian DTB | Target Kernel / Lingkungan | Patch SDIO Wi-Fi & Unbind Script | TrustZone Memory Shield (48 MB) | Kasus Penggunaan yang Direkomendasikan |
| :--- | :--- | :---: | :---: | :--- |
| **`meson-g12a-b860h-v5-v3.dtb`** | Linux 6.12+ (Internal eMMC / Direct Boot) | Ya (`no-1-8-v` + SDR104 100 MHz + `cap-sdio-irq`) | **48 MB (`no-map`)** | **Terbaru & Paling Direkomendasikan untuk ZTE B860H V5.** Dilengkapi TrustZone shield 48 MB (tanpa overlap), `cap-sdio-irq`, thermal trips vendor (70°C / 110°C), SD card 50 MHz (`cd-gpios`), dan `gpio-keys-polled`. |
| **`meson-g12a-b860h-v5-v2-rev1.dtb`** | Linux 6.12+ (Alternatif) | Ya (`no-1-8-v` + SDR104 100 MHz + `cap-sdio-irq`) | **48 MB (`no-map`)** | Revisi sebelumnya dengan tabel voltase & thermal trips vendor (digantikan oleh `v3`). |
| **`meson-g12a-b860h-v5-v2.dtb`** | Linux 6.12+ (Alternatif) | Ya (`no-1-8-v` + SDR104 100 MHz + `cap-sdio-irq`) | **48 MB (`no-map`)** | Revisi sebelumnya dengan tabel voltase & thermal trips vendor (digantikan oleh `v3`). |
| **`meson-g12a-b860h-v5-v1.dtb`** | Linux 6.12+ (Alternatif) | Ya (`no-1-8-v` + SDR104 100 MHz) | **48 MB (`no-map`)** | Revisi awal eMMC dengan TrustZone memory shield 48 MB (digantikan oleh `v3`). |
| **`meson-g12a-b860h-v5.dtb`** | Linux 6.x (Boot MicroSD / USB) | Ya (`no-1-8-v` + SDR104) | 32 MB (Standar) | DTB dasar standar untuk boot MicroSD atau USB eksternal (digantikan oleh `v3`). |

---

## 2. Analisis Hardware & Solusi Teknis

### A. Mismatch Voltase SDIO Wi-Fi Saat Warm Reboot (Tersedia di Seluruh Varian)
Pada ZTE ZXV10 B860H V5 (Amlogic S905X2 / Meson G12A), jalur listrik modul nirkabel MediaTek MT7668 (`VDDAO_3V3` dan `VDDAO_1V8`) bertipe **Always-On** fisik (tegangan tetap mengalir saat software reboot).
Pada DTB bawaan Armbian, kontroler SDIO mencoba menegosiasikan penurunan voltase pensinyalan ke 1.8V UHS (`sd-uhs-sdr104`). Begitu MT7668 beralih ke 1.8V, saat STB di-reboot secara software (`reboot`), prosesor Amlogic menyala pada default 3.3V sementara chip masih terkunci di 1.8V. Hal ini memicu deadlock:
```text
meson-gx-mmc ffe03000.mmc: no support for card's volts
mmc2: error -22 whilst initialising SDIO card
```
sehingga antarmuka Wi-Fi (`wlan0`) selalu hilang setiap kali di-reboot, kecuali adaptor listrik dicabut-colok (Cold Boot).

Menambahkan properti resmi kernel `no-1-8-v;` pada node kontroler SDIO (`mmc@ffe03000`) menginstruksikan MMC core untuk strictly bertahan pada pensinyalan **3.3V High-Speed (50 MHz)**:
- Tidak ada mismatch voltase saat software reboot.
- Wi-Fi bertahan hidup dan stabil 100% setelah perintah `reboot`.
- Bandwidth bus SDIO tetap stabil hingga 200 Mbps (25 MB/s).

### B. Tabrakan Memori TrustZone pada Booting Internal eMMC (Tersedia di `v1`–`v3`, Direkomendasikan: `meson-g12a-b860h-v5-v3.dtb`)
Firmware bawaan ZTE mengunci memori DRM TrustZone (`tee.img`) hingga batas fisik `0x08000000` (128 MB). DTB bawaan hanya mendeklarasikan 32 MB (`secmon@5300000` hingga `0x072FFFFF` / 115 MB). Akibatnya, kernel Linux 6.12+ mengalokasikan initramfs atau slab object di RAM fisik `0x075ee000` - `0x07677000`, memicu proteksi hardware bus AXI Amlogic:
```text
Internal error: synchronous external abort: 0000000096000010 [#1] SMP
Kernel panic - not syncing: Asynchronous SError Interrupt
```
Memperluas kavling `secmon@5300000` menjadi **48 MB (`0x03000000`)** berstatus `no-map` mengunci memori fisik dari `0x05300000` s.d. `0x08300000`, menjamin booting dari internal eMMC berjalan 100% mulus tanpa kernel panic.

---

## 3. Petunjuk Pemasangan (Armbian)

### Langkah A: Unduh & Pasang DTB (Direkomendasikan: V3)
```bash
# Cadangkan DTB lama
sudo cp /boot/dtb/amlogic/meson-g12a-b860h-v5.dtb /boot/dtb/amlogic/meson-g12a-b860h-v5.dtb.bak

# Unduh langsung DTB Varian V3 terbaru ke direktori aktif saat ini
wget https://raw.githubusercontent.com/elsangithub/mt7668-driver/main/dtb/amlogic/meson-g12a-b860h-v5-v3.dtb

# Salin ke /boot/dtb/amlogic/
sudo cp meson-g12a-b860h-v5-v3.dtb /boot/dtb/amlogic/meson-g12a-b860h-v5.dtb
sudo sync
```

*(Jika secara khusus ingin memakai DTB dasar standar lama untuk boot MicroSD/USB eksternal, ganti URL/nama file di atas dengan `meson-g12a-b860h-v5.dtb`.)*

### Langkah B: Salin U-Boot (`u-boot.ext` / `u-boot.emmc`) — S905X2 / B860H V5
Berdasarkan [`ophub/amlogic-s9xxx-armbian`](https://github.com/ophub/amlogic-s9xxx-armbian/issues/3565) (Issue #3565), ZTE B860H V5 (Amlogic S905X2 / G12A) memerlukan penyalinan `u-boot-x96max.bin` menjadi `u-boot.ext` di partisi `/boot` (serta `u-boot.emmc` untuk booting dari eMMC internal):

```bash
cd /boot
sudo cp -f u-boot-x96max.bin u-boot.ext
sudo cp -f u-boot-x96max.bin u-boot.emmc
sudo chmod +x u-boot.ext u-boot.emmc
sudo sync
```

> **Catatan:** Jika eMMC masih berisi Android 9 bawaan, picu boot pertama dari MicroSD/USB via ADB dengan perintah `adb reboot update` (dan pastikan `u-boot.ext` berada di root partisi `BOOT`). Setelah memperbarui DTB, lakukan **1 kali Cold Boot** (cabut kabel adaptor daya selama 10 detik lalu colokkan kembali) untuk membersihkan sisa penguncian voltase lama. Mulai sekarang, reboot software biasa (`sudo reboot`) akan mempertahankan koneksi Wi-Fi secara otomatis dan stabil!
