# Device Tree Blobs (DTB) for Amlogic TV Boxes

This directory provides pre-compiled and tested Device Tree Blobs (`.dtb`) and sources (`.dts`) specifically modified to resolve hardware quirks on certain Amlogic TV box platforms running Linux / Armbian.

---

## 1. ZTE ZXV10 B860H V5 DTB Variants

| DTB Variant | Target Kernel / Environment | SDIO Wi-Fi & Unbind Script Fix | TrustZone Memory Shield (48 MB) | Recommended Use Case |
| :--- | :--- | :---: | :---: | :--- |
| **`meson-g12a-b860h-v5-v3.dtb`** | Linux 6.12+ (Internal eMMC / Direct Boot) | Yes (`no-1-8-v` + SDR104 100 MHz + `cap-sdio-irq`) | **48 MB (`no-map`)** | **Latest & Recommended for ZTE B860H V5.** Includes 48 MB TrustZone shield (no overlap), `cap-sdio-irq`, vendor thermal trips (70°C / 110°C), SD card 50 MHz (`cd-gpios`), and `gpio-keys-polled`. |
| **`meson-g12a-b860h-v5-v2-rev1.dtb`** | Linux 6.12+ (Alternative) | Yes (`no-1-8-v` + SDR104 100 MHz + `cap-sdio-irq`) | **48 MB (`no-map`)** | Previous revision with vendor voltage table and thermal trips (superseded by `v3`). |
| **`meson-g12a-b860h-v5-v2.dtb`** | Linux 6.12+ (Alternative) | Yes (`no-1-8-v` + SDR104 100 MHz + `cap-sdio-irq`) | **48 MB (`no-map`)** | Previous revision with vendor voltage table and thermal trips (superseded by `v3`). |
| **`meson-g12a-b860h-v5-v1.dtb`** | Linux 6.12+ (Alternative) | Yes (`no-1-8-v` + SDR104 100 MHz) | **48 MB (`no-map`)** | Earlier eMMC revision with 48 MB TrustZone memory shield (superseded by `v3`). |
| **`meson-g12a-b860h-v5.dtb`** | Linux 6.x (MicroSD / USB Boot) | Yes (`no-1-8-v` + SDR104) | 32 MB (Standard) | Standard base DTB for external MicroSD or USB boot (superseded by `v3`). |

---

## 2. Hardware Quirks & Solutions

### A. Wi-Fi Warm Reboot Mismatch (Fixed in All Variants)
On the ZTE ZXV10 B860H V5 (Amlogic S905X2 / Meson G12A), the power supplies to the MediaTek MT7668 wireless module (`VDDAO_3V3` and `VDDAO_1V8`) are fixed **Always-On** hardware rails. 
In the stock Armbian DTB, the SDIO host controller attempts a 1.8V UHS voltage switch (`sd-uhs-sdr104`). Once the MT7668 switches to 1.8V, subsequent software warm reboots (`reboot`) cause the host to boot back up at 3.3V while the chip remains locked in 1.8V mode. This triggers:
```text
meson-gx-mmc ffe03000.mmc: no support for card's volts
mmc2: error -22 whilst initialising SDIO card
```
and Wi-Fi (`wlan0`) completely disappears on every reboot unless the power cable is physically disconnected (Cold Boot).

Adding `no-1-8-v;` to the SDIO host controller node (`mmc@ffe03000`) tells the Linux MMC core to strictly maintain standard **3.3V High-Speed (50 MHz)** signaling:
- Zero voltage mismatch occurs across reboots.
- Wi-Fi survives software reboots (`reboot`) 100% reliably.
- SDIO bus speed remains rock-solid at up to 200 Mbps (25 MB/s).

### B. TrustZone Collision on Internal eMMC Boot (Fixed in `v1`–`v3`, Recommended: `meson-g12a-b860h-v5-v3.dtb`)
ZTE factory firmware reserves TrustZone DRM memory (`tee.img`) up to `0x08000000` (128 MB). Stock DTBs only declare 32 MB (`secmon@5300000` up to `0x072FFFFF` / 115 MB), causing Linux 6.12+ kernel to allocate initramfs or slab objects in reserved physical RAM (`0x075ee000` - `0x07677000`), triggering hardware AXI bus security aborts:
```text
Internal error: synchronous external abort: 0000000096000010 [#1] SMP
Kernel panic - not syncing: Asynchronous SError Interrupt
```
Expanding `secmon@5300000` to **48 MB (`0x03000000`)** with `no-map` shields physical RAM from `0x05300000` to `0x08300000`, guaranteeing 100% stable booting directly from internal eMMC.

---

## 3. Installation Instructions (Armbian)

### Step A: Download & Replace DTB (Recommended: V3)
```bash
# Backup existing DTB
sudo cp /boot/dtb/amlogic/meson-g12a-b860h-v5.dtb /boot/dtb/amlogic/meson-g12a-b860h-v5.dtb.bak

# Download latest V3 DTB directly into your current directory
wget https://raw.githubusercontent.com/elsangithub/mt7668-driver/main/dtb/amlogic/meson-g12a-b860h-v5-v3.dtb

# Copy to /boot/dtb/amlogic/
sudo cp meson-g12a-b860h-v5-v3.dtb /boot/dtb/amlogic/meson-g12a-b860h-v5.dtb
sudo sync
```

*(If you specifically want the older standard base DTB for external MicroSD/USB boot, replace the URL/filename above with `meson-g12a-b860h-v5.dtb`.)*

### Step B: Copy U-Boot (`u-boot.ext` / `u-boot.emmc`) — S905X2 / B860H V5
Per [`ophub/amlogic-s9xxx-armbian`](https://github.com/ophub/amlogic-s9xxx-armbian/issues/3565) (Issue #3565), ZTE B860H V5 (Amlogic S905X2 / G12A) requires copying `u-boot-x96max.bin` to `u-boot.ext` in the `/boot` partition (and `u-boot.emmc` for internal eMMC booting):

```bash
cd /boot
sudo cp -f u-boot-x96max.bin u-boot.ext
sudo cp -f u-boot-x96max.bin u-boot.emmc
sudo chmod +x u-boot.ext u-boot.emmc
sudo sync
```

> **Note:** On stock Android 9 eMMC, trigger the first boot from MicroSD/USB via ADB with `adb reboot update` (or keep `u-boot.ext` in the root of the FAT `BOOT` partition). After updating the DTB, perform **one Cold Boot** (unplug DC power cable for 10 seconds, then plug back in) to reset any residual 1.8V chip state. Normal software reboots (`sudo reboot`) will keep Wi-Fi working seamlessly!
