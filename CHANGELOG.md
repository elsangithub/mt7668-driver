# Changelog

All notable changes to the **MediaTek MT7668 Linux DKMS Driver** will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

---

## [Unreleased]

### Added
- **Centralized Kernel Compatibility Header (`os/linux/include/gl_compat.h`, included from `os/linux/include/gl_os.h`)**:
  - Consolidated feature-detection macros (all overridable via compiler flags for backported vendor kernels): `MTK_HAVE_PROC_OPS`, `MTK_HAVE_CFG80211_LINKS`, `MTK_HAVE_CFG80211_AP_UPDATE`, `MTK_HAVE_CFG80211_WDEV_CALLBACKS`, `MTK_HAVE_CFG80211_RADIO_IDX`, `MTK_HAVE_CFG80211_COOKIE_VALUE`, `MTK_HAVE_NDO_SIOCDEVPRIVATE`, and `MTK_CFG80211_CH_SWITCH_NOTIFY_ARGS`.
  - Added `mtk_cfg80211_ch_switch_notify()` inline helper matching real argument counts across LTS series (`5.4–5.15`: 2 args, `6.0–6.2`: 3 args, `6.3–6.8`: 4 args, `>= 6.9`: 3 args).

### Changed
- **Unified `cfg80211` Callback Guards (`os/linux/gl_cfg80211.c`, `os/linux/gl_p2p_cfg80211.c`, `os/linux/include/gl_cfg80211.h`, `os/linux/include/gl_p2p_ioctl.h`)**:
  - Replaced all scattered `#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0))` checks with `MTK_HAVE_CFG80211_WDEV_CALLBACKS`.
  - Guarded `mtk_p2p_cfg80211_set_wiphy_params`, `mtk_p2p_cfg80211_set_txpower`, and `mtk_p2p_cfg80211_get_txpower` with `MTK_HAVE_CFG80211_RADIO_IDX`.
  - Guarded `remain_on_channel` and `mgmt_tx` (STA & P2P) with `MTK_HAVE_CFG80211_COOKIE_VALUE` (`u64 cookie` by value on `6.17+`/backport preserves kernel-supplied cookie; legacy `u64 *cookie` on `<= 6.16` assigns `*cookie = prGlueInfo->u8Cookie++` / `prGlueP2pDevInfo->u8Cookie++` matching `mt7663-driver` commit `0de2d72`).
- **Multi-Kernel LTS Compatibility Fixes (`os/linux/gl_kal.c`, `os/linux/gl_p2p_kal.c`, `os/linux/gl_proc.c`, `os/linux/gl_p2p_cfg80211.c`, `mgmt/p2p_func.c`)**:
  - Guarded `cfg80211_roam_info.links[0]` and `cfg80211_connect_resp_params.links[0]` with `MTK_HAVE_CFG80211_LINKS` (`6.0+`), fixing build errors on Linux `5.4`, `5.10`, and `5.15`.
  - Switched all procfs operator tables (`gl_kal.c`, `gl_proc.c`) to `MTK_PROC_OPS` (`struct proc_ops` `>= 5.6`, `struct file_operations` `< 5.6`).
  - Guarded `mtk_p2p_cfg80211_change_beacon` with `MTK_HAVE_CFG80211_AP_UPDATE` (`>= 6.7`), fixing build errors on Linux `6.1` and `6.6`.
  - Replaced scattered `cfg80211_ch_switch_notify` `#if` blocks in `mgmt/p2p_func.c` with `mtk_cfg80211_ch_switch_notify()`.
- **Linux 7.2–7.4 Readiness & Structural Cleanups**:
  - Replaced all 8 `strncpy()` occurrences across `os/linux/include/gl_kal.h` (`kalStrnCpy`), `os/linux/gl_wext.c`, and `common/wlan_lib.c` with `strscpy()` / `strscpy_pad()`.
  - Migrated `ndo_do_ioctl` to `ndo_siocdevprivate` (`>= 5.15`) via `wlanSiocDevPrivate` / `p2pSiocDevPrivate` wrappers (`os/linux/gl_init.c`, `os/linux/gl_p2p.c`).
  - Updated `wlanHardStartXmit` and `p2pHardStartXmit` return types from `int` to `netdev_tx_t`.
  - Removed redundant legacy `mtk_sdio_driver.drv.suspend` / `.resume` assignments in `os/linux/hif/sdio/sdio.c` (keeping `.pm = &mtk_sdio_pm_ops`).
  - Migrated direct `f_op->read` / `f_op->write` & `f_pos` calls in `os/linux/platform.c` and `os/linux/gl_kal.c` to `kernel_read()` / `kernel_write()`.
  - Changed DKMS parallel build flag in `dkms.conf` from `-j$(nproc)` to `-j3` to reduce CPU/RAM load during on-device builds.
  - Removed unimplemented `NL80211_IFTYPE_ADHOC` advertisement from `prWiphy->interface_modes` in `os/linux/gl_init.c` (kept `NL80211_IFTYPE_STATION`).
- **Removed `-Wno-incompatible-pointer-types` (`Makefile`) & Fixed All Exposed ABI Mismatches (`os/linux/include/gl_compat.h`, `os/linux/gl_cfg80211.c`, `os/linux/gl_p2p_cfg80211.c`, `os/linux/include/gl_cfg80211.h`, `os/linux/include/gl_p2p_ioctl.h`)**:
  - Removed `-Wno-incompatible-pointer-types` from `Makefile` so future callback signature mismatches fail fast at compile time instead of being silently masked.
  - Added `MTK_HAVE_CFG80211_KEY_TYPE` (`add_key`, `get_key`, `del_key`: `enum nl80211_key_type` vs `bool pairwise` on `6.17+`/backport).
  - Guarded `get_station` (STA) with `MTK_HAVE_CFG80211_WDEV_CALLBACKS` (`struct wireless_dev *` + `ndev = wdev ? wdev->netdev : NULL`).
  - Added `MTK_HAVE_CFG80211_RADAR_LINK_ID` (`start_radar_detection` `int link_id` on `>= 6.12`) and `MTK_HAVE_CFG80211_TXPOWER_LINK_ID` (`get_tx_power` `unsigned int link_id` on `6.17+`/backport).
  - Guarded `int/unsigned int link_id` with `MTK_HAVE_CFG80211_LINKS` (`>= 6.0`) in `add_key`, `get_key`, `del_key`, `set_default_key`, `set_mgmt_key` (STA & P2P), `tdls_mgmt` (STA), `stop_ap` (P2P), and `set_bitrate_mask` (P2P).
- **Compile Verification (`check-kernel-matrix.sh --repo /root/mt7668-driver`, strict without `-Wno-incompatible-pointer-types`)**:
  - `PASS` (0 errors, 0 incompatible-pointer warnings): `5.10.276`, `5.15.227`, `6.1.196`, `6.6.166`, `6.12.123`, `6.18.71`.
  - `5.4.302`: 0 C-compile errors & 0 incompatible-pointer warnings (`wlan_mt7668.o` & `MODPOST` succeeded; linking stopped only because `arch/arm64/kernel/module.lds` is missing from the cached `kheaders/5.4` tree).
  - `7.3`: `SKIP` (no cached header tree available yet).

### Known Limitations / Pending
- **`set_default_key` (STA & P2P)** already guards `int link_id` (`>= 6.0`), but still takes `struct net_device *` because all available headers (`5.4`–`6.18.71-ophub`) still use `struct net_device *`. Will be guarded for `struct wireless_dev *` once `7.x` headers are available to verify.

---

## [2.0.6] - 2026-12-26

### Fixed
- **Boot-Ordering Regression for TCPMSS Clamping (`system/etc/systemd/system/mt7668-network-tune.service`)**:
  - Changed systemd ordering from `After=network-pre.target` / `Before=network.target` to `After=network.target network-online.target` with `Wants=network.target network-online.target`.
  - Fixes a regression introduced in `v2.0.5` after removing `/etc/modules-load.d/wlan_mt7668.conf` (moving to `udev` auto-loading), where `mt7668-network-tune.service` ran before `wlan0` existed and silently exited `0` with zero IPv4/IPv6 TCPMSS rules installed.
- **Dedicated `ap0` Role Lookup Failure (`-EINVAL` on `NEW_KEY`/`DEL_KEY`/`DEL_STATION`) (`os/linux/gl_p2p_cfg80211.c`)**:
  - Expanded `mtk_Netdev_To_RoleIdx()` loop from `prGlueInfo->prAdapter->prP2pInfo->u4DeviceNum` to `KAL_P2P_NUM` with a `prGlueInfo->prP2PInfo[u4Idx] == NULL` guard (matching `mt7663-driver`).
- **`cfg80211_ops` Callback Signature Mismatch on Linux < 6.17 (`os/linux/gl_p2p_cfg80211.c`, `os/linux/gl_cfg80211.c`, headers)**:
  - Guarded `add_key`, `get_key`, `del_key`, `set_default_mgmt_key`/`set_mgmt_key`, `add_station`, `del_station`, `change_station`, and `get_station` with `#if (LINUX_VERSION_CODE >= KERNEL_VERSION(6, 17, 0))` so kernels `5.x–6.16` receive `struct net_device *` while `6.17+/6.18+` keep `struct wireless_dev *wdev`.
  - Fixes the fatal bogus `wdev->netdev` dereference on Linux `6.12.112-ophub` (masked by `-Wno-incompatible-pointer-types`) that caused `hostapd` `NEW_KEY`, `DEL_KEY`, and `DEL_STATION` on `ap0` to always fail with `-22 (-EINVAL)`.

---

## [2.0.5] - 2026-12-13

### 🔧 Coexistence-Safe Udev Module Loading & Upgrade Stability
This release aligns `mt7668-dkms` post-installation behavior with `mt7663-dkms` for seamless side-by-side coexistence on universal Armbian images and safer over-the-air upgrades.

### Changed
- **Hardware-Triggered `udev` Module Loading & Safe Reboot Activation (`debian/postinst`, `mt7668-irq-tune.sh`)**:
  - Removed forced creation of `/etc/modules-load.d/wlan_mt7668.conf` (and cleaned up any legacy file during upgrade), relying on `depmod -a` and `MODULE_DEVICE_TABLE(sdio, ...)` (`0x037a:0x7608` / `0x6602`) so `wlan_mt7668` is loaded at boot only when MT7668 hardware is actually present.
  - Removed live SDIO handoff commands (`modprobe -r btmtksdio btmtk wlan_mt76x8_sdio`, `modprobe wlan_mt7668`, `ip link set wlan0 up`, and unfiltered `udevadm trigger`) from `debian/postinst` to prevent hangs on fresh installs (verified on Armbian Linux `6.18.66-ophub`, where `wlan_mt76x8_sdio`, `btmtksdio`, and `btmtk` are already loaded and bound to the SDIO bus prior to installation) and coexistence hosts where another driver still holds the SDIO bus; `blacklist-mt7668-bluetooth.conf` blocks all three conflicting modules cleanly upon reboot and services are enabled for clean activation after reboot.
  - Added driver ownership guard in `mt7668-irq-tune.sh` (`*mt7668*`) so udev triggers never modify IRQ/RPS/XPS settings of companion Wi-Fi drivers.
  - Removed `systemctl restart wpa_supplicant` and `systemctl restart NetworkManager` from `postinst` to prevent dropping active SSH-over-Wi-Fi sessions during package installation or upgrade.

---

## [2.0.4] - 2026-12-03

### ⚙️ Kernel >= 5.9 RT Thread Priority, SDIO IRQ/RPS/XPS Isolation & Clean Purge
This release brings real-time `SCHED_FIFO` scheduling parity for driver worker threads on modern Linux 5.9+ kernels, isolates SDIO hardware interrupts from network RPS/XPS softirqs, and adds clean Debian package purge support.

### Changed
- **Kernel >= 5.9 Real-Time Thread Scheduling & CPU2-3 Isolation (`os/linux/gl_init.c`, `os/linux/gl_kal.c`)**:
  - Added `sched_set_fifo_low()` (`SCHED_FIFO 1`, below MMC IRQ `FIFO 50`) for `main_thread`, `hif_thread`, and `rx_thread` on Linux `5.9+` when `ThreadSched` is set to `SCHED_FIFO` or `SCHED_RR`.
  - On 4+ core SoCs (`num_online_cpus() >= 4`), isolated `hif_thread`, `rx_thread`, and `main_thread` to `CPU2-3` (clearing `CPU0` and `CPU1`), leaving `CPU1` free from Wi-Fi driver RT preemption for dedicated user-space workloads.
- **SDIO IRQ/RPS Isolation & Per-Queue XPS (`system/usr/lib/udev/mt7668-irq-tune.sh`)**:
  - Dynamically detects the active MT7668 SDIO host IRQ, pins it to `CPU2`, assigns `rps_cpus` exclusively to `CPU3` (`8` on 4-core SoCs) with `rps_flow_cnt=0`, and pins per-queue `xps_cpus` across `CPU2-3` (`tx-0..3`) so `CPU0` and `CPU1` remain free of Wi-Fi softirqs.
- **Sysctl Scope Cleanup (`system/etc/sysctl.d/99-mt7668-throughput.conf`)**:
  - Removed OS-global `net.core.rmem_max` and `net.core.wmem_max`, retaining driver-specific TCP/RFS/backlog tuning parameters.

### Added
- **Clean Package Purge (`debian/postrm`, `build-deb.sh`)**:
  - Added `debian/postrm` to run `depmod -a` and `systemctl daemon-reload` cleanly upon package removal or `dpkg -P` purge.

---

## [2.0.3] - 2026-11-25

### ⚡ Direct RX Packet Delivery & Elimination of `rx_thread` Starvation
This release introduces high-performance zero-copy Direct RX packet delivery (`HAL_IS_RX_DIRECT`) to eliminate latency jitter and CPU starvation on modern Linux 6.x kernels, and expands the ZTE B860H V5 device tree suite with vendor Android 9 voltage and thermal trip tables.

### Added
- **Official ZTE ZXV10 B860H V5 DTB Suite Revision (`v2` & `v2-rev1`)**:
  - Added `meson-g12a-b860h-v5-v2.dtb` and `meson-g12a-b860h-v5-v2-rev1.dtb` featuring stock Android 9 vendor thermal trip limits and dynamic voltage-scaling tables for optimal SoC stability.
- **Bundled MTU Black Hole Mitigation & TCPMSS Clamping Service (`mt7668-network-tune`)**:
  - Added `mt7668-network-tune.sh` and `mt7668-network-tune.service` to automatically apply `TCPMSS --clamp-mss-to-pmtu` across IPv4 (`iptables`) and IPv6 (`ip6tables`) on `FORWARD`, `OUTPUT`, and `POSTROUTING` chains for MT7668 interfaces.
  - Updated `99-mt7668-throughput.conf` with proactive `net.ipv4.tcp_mtu_probing = 2` and `net.ipv4.tcp_slow_start_after_idle = 0` to eliminate connection stalls and keep WebSocket congestion windows open.

### Fixed
- **Preserve Hardware eFuse MAC Address Under Buffer Mode (`os/linux/gl_kal.c`)**:
  - Fixed `kalRetrieveNetworkAddress` so `wlanExtractBufferBin` (`EEPROM_MT7668.bin`) no longer overwrites the chip's genuine hardware eFuse MAC address (`fgIsEmbbededMacAddrValid == TRUE`), falling back to the EEPROM binary MAC only when hardware eFuse MAC is absent/invalid. Eliminates duplicate MAC (`34:75:63:1a:e6:dd`) and DHCP IP conflicts across multiple devices.
- **Hardware-Enforced `max_mtu = 1408` Lock (`gl_init.c`, `gl_p2p.c`, `gl_p2p_cfg80211.c`)**:
  - Enforced `mtu = 1408` and `max_mtu = 1408` across `wlan0` and AP/P2P (`ap0`/`p2p0`) netdevices, preventing NetworkManager, DHCP, or user-space tools from raising MTU to 1500 and triggering Amlogic SDIO TX FIFO overflows (`WASR = 0x00000002`).
- **IPv4 vs IPv6 TX Checksum Offload Separation (`os/linux/gl_kal.c`)**:
  - Fixed `kalQueryTxChksumOffloadParam` so `TX_CS_IP_GEN` is only applied to IPv4 (`ETH_P_IP`) packets, while IPv6 (`ETH_P_IPV6`) packets receive `TX_CS_TCP_UDP_GEN` only.
- **Low-Latency Firmware Profile Tuning (`system/lib/firmware/wifi.cfg`)**:
  - Increased `HifTxLoop` (16 → 32) and `OsTxLoop` (8 → 16) to drain TX queues faster, enabled `StbcRx 1` and `StaVHTBfee 1` for stronger reception and beamforming feedback, while keeping `AmsduInAmpduTx 0` and `VhtAmsduInAmpduTx 0` for low-latency small-packet delivery.
- **Direct RX Packet Delivery & Elimination of `rx_thread` Starvation (`include/nic/hal.h`)**:
  - Enabled `HAL_IS_RX_DIRECT(_prAdapter) TRUE` across SDIO and PCIe bus architectures.
  - Packets read by `hif_thread` from the SDIO bus are now delivered immediately to the Linux network stack (`netif_rx`) under `SPIN_LOCK_RX_DIRECT` without intermediate memory queueing in `rRxQueue`.
  - Eliminates CPU starvation of `rx_thread` caused by high-priority threaded MMC interrupts (`irq/23-ffe03000.mmc` running at `SCHED_FIFO 50`) on modern Linux kernels (Linux 6.12+), preventing packet backlog stalls, latency spikes, and real-time WebSocket stream disconnects.
  - Eliminates spinlock contention on `SPIN_LOCK_RX_TO_OS_QUE` and context-switch latency between kernel threads.

---

## [2.0.2] - 2026-11-10

### 🚀 Amlogic Warm Reboot Fix, Systemd Shutdown Script & ZTE B860H V5 Support
This release introduces critical fixes for warm reboot deadlocks on Amlogic TV boxes with Always-On power rails (specifically ZTE ZXV10 B860H V5), resolves a silent failure in `mt7668-shutdown.service`, and includes an officially tested DTB.

### Added
- **Official ZTE ZXV10 B860H V5 DTB Suite (`meson-g12a-b860h-v5.dtb` & `meson-g12a-b860h-v5-v1.dtb`)**:
  - Added standard pre-compiled binary DTB, source DTS, and patch (`no-1-8-v;`) resolving the hardware Always-On power rail warm reboot lockup on ZTE B860H V5.
  - Added specialized eMMC DTB (`meson-g12a-b860h-v5-v1.dtb`) with 48 MB TrustZone Memory Shield (`secmon@5300000` `no-map`) preventing kernel panic (`Synchronous External Abort 0x96000010`) on direct internal eMMC boot under Linux 6.12+, while maintaining full SDR104 100 MHz SDIO performance.
  - Added bilingual installation guides (`dtb/README.md` and `dtb/README.id.md`) for Armbian users.
- **Dedicated Shutdown Helper Script (`/usr/sbin/mt7668-shutdown.sh`)**:
  - Implemented standalone POSIX shell script installed with `755` permissions to cleanly unload `wlan_mt7668` and unbind the SDIO host controller (`ffe03000*`) before reboot or shutdown targets.
- **Single Source of Truth (SSOT) Version Synchronization (`sync-version.sh`)**:
  - Added automation script to ensure atomic, verified synchronization of version numbers and release asset links across all package metadata and documentation.

### Fixed
- **Systemd Inline Syntax Silent Failure in `mt7668-shutdown.service`**:
  - Fixed a syntax bug where systemd interpreted `${d##*/}` as an internal variable evaluating to an empty string `""`, causing unbind commands to be rejected by the kernel. Now cleanly invokes `/usr/sbin/mt7668-shutdown.sh`.
- **Amlogic Always-On Power Rail Warm Reboot Deadlock (`error -22`)**:
  - Identified root cause of `meson-gx-mmc: no support for card's volts` and `Card stuck being busy!`: Always-On rails keep MT7668 locked in 1.8V mode while SoC reboots at 3.3V. Enforcing 3.3V signaling via `no-1-8-v;` in the B860H V5 DTB eliminates voltage mismatch and guarantees 100% stable warm reboots.

---

## [2.0.1] - 2026-11-07

### 🛠️ Multi-Kernel Stability & UsrMerge Compliance Release
This maintenance and stability release ports critical data-plane and multi-kernel fixes from the upstream MT7663 ecosystem, resolving kernel oops on station association across LTS kernels and enforcing modern UsrMerge filesystem compliance.

### Added
- **Full Co-existence & Driver Isolation with MT7663**:
  - Renamed SDIO driver instance in `os/linux/hif/sdio/sdio.c` from generic `"wlan"` to `"wlan_mt7668"` to prevent kernel `driver_register` `-EBUSY` collision when both MT7663 and MT7668 modules are loaded.
  - Isolated kernel `/proc/net/` debug and MET trace directories to `wlan_mt7668` (`os/linux/gl_proc.c`) and `wlan_mt7668_met` (`os/linux/gl_kal.c`), eliminating kernel `proc_register` "already registered" warnings and call traces during multi-driver boot.
  - Blacklisted obsolete distro-provided MT7668 driver (`wlan_mt76x8_sdio`) in `blacklist-mt7668-bluetooth.conf` and `debian/postinst` to prevent `udev-worker` from binding competing legacy drivers on Ophub Armbian kernels.
  - Namespaced system integration files to `99-mt7668-throughput.conf`, `99-mt7668-performance.rules`, and `mt7668-irq-tune.sh` to allow seamless parallel installation with `mt7663-dkms` on universal OS images.
  - Added module active guard (`if lsmod | grep -q "^wlan_mt7668"; then ... fi`) to `mt7668-shutdown.service` so unbind operations only execute when MT7668 hardware is active.
- **Global Station Record Lookup Fallback (`cnmGetAnyStaRecByAddress`)**:
  - Implemented `cnmGetAnyStaRecByAddress()` in `mgmt/cnm_mem.c` and declared in `include/mgmt/cnm_mem.h` to look up active station records across all BSS indices.
  - Added fallback in `nicEventAddPkeyDone` (`nic/nic_cmd_event.c` and `nic/nic_rx.c`) preventing BSS index mismatches on virtual interface `ap0` from dropping pairwise key completion notifications.
- **WPA2/WPA3 Data-Plane Queue Unlocking (`fgIsTxKeyReady`)**:
  - Explicitly unlocked the transmission queue (`fgIsTxKeyReady = TRUE`) and updated station queues (`qmUpdateStaRec`) immediately upon pairwise key installation in `os/linux/gl_p2p_cfg80211.c` (`mtk_p2p_cfg80211_add_key`).
  - Resolves connection loops where client stations authenticate successfully but experience zero data throughput ("connected without internet").
- **Universal SDIO Controller Device Matching (`ffe03000*`)**:
  - Updated `mt7668-shutdown.service` to discover and unbind `/sys/bus/platform/drivers/meson-gx-mmc/ffe03000*` dynamically using wildcard matching, with `TimeoutStartSec=2`.
  - Ensures clean SDIO reset and reliable warm reboots on FiberHome HG680-FJ regardless of whether the device label is `.sd` or `.mmc`.

### Fixed
- **Multi-Kernel Station Update Compatibility (`kalP2PGOStationUpdate`)**:
  - Added preprocessor guard `#if (CFG80211_VERSION_CODE >= KERNEL_VERSION(6, 14, 0))` in `os/linux/gl_p2p_kal.c`.
  - Passes `struct net_device *` (`aprRoleHandler`) on Linux kernels < 6.14 (including Linux 5.10 LTS and 6.12 LTS Ophub), and `struct wireless_dev *` (`ieee80211_ptr`) on Linux 6.14+.
  - Fixes fatal kernel oops and `main_thread` crash when stations associate or disconnect.
- **Accurate Linux Mainline 6.12+ `cfg80211_cac_event` Boundary**:
  - Corrected macro guard in `os/linux/gl_p2p_kal.c` to `#if KERNEL_VERSION(6, 12, 0) <= CFG80211_VERSION_CODE`.
  - Resolves compilation error (`too many arguments to function ‘cfg80211_cac_event’`) on intermediate Linux kernels (such as Ubuntu 6.8 LTS).
- **Key Index Bitmask Authenticator Check (`wlanoidSetAddKey`)**:
  - Explicitly permitted `IS_AUTHENTICATOR` (`BIT(28)`) in `common/wlan_oid.c` key index exception validation.
- **UsrMerge Packaging Compliance (`build-deb.sh`)**:
  - Relocated firmware installation destination from `./lib/firmware/` to `./usr/lib/firmware/` in Debian package build process.
  - Prevents `dpkg -x` manual extractions from breaking the modern Debian/Armbian `/lib -> usr/lib` symlink and causing boot panics.

---

## [2.0.0] - 2026-11-02

### 🚀 Major Architectural Leap (Elsangithub Production Release)
This release represents a major evolutionary jump for the MediaTek MT7668 SDIO Wi-Fi driver, bringing it to full functional, throughput, and packaging parity with the acclaimed `mt7663-driver` ecosystem. The headline capability is the porting and introduction of **Dedicated AP Mode (`ap_mode` / `ap0`)**, turning FiberHome HG680-FJ (Amlogic S905X2 / Meson G12A) TV boxes into enterprise-grade 5 GHz 802.11ac Hotspot Routers and Wi-Fi Repeaters.

### Added
- **Dedicated AP Mode & Modular Kernel Parameter (`ap_mode`)**:
  - Implemented dynamic runtime module parameter `ap_mode` in `os/linux/gl_init.c`:
    - `ap_mode=0` (Default): Pure client station mode (`wlan0` only). Zero overhead, maximum stability for general desktop/server deployments.
    - `ap_mode=1`: Dedicated SoftAP mode. Automatically registers and instantiates the virtual interface `ap0` alongside `wlan0` at driver probe time. Ideal for companion routing packages like `mt7663-router-webui` and standalone `hostapd`.
    - `ap_mode=2`: Dual AP mode (dual AP virtual interfaces).
    - `ap_mode=3`: P2P + AP concurrent mode.
  - Added configuration template file `/etc/modprobe.d/mt7668.conf`.
- **Native SMP Multi-Core CPU Affinity in Kernel C (`gl_kal.c`)**:
  - Implemented `set_cpus_allowed_ptr` on `hif_thread`, `rx_thread`, and `main_thread` directly inside kernel thread entry points.
  - Automatically isolates all network traffic processing from CPU0 (`cpumask_clear_cpu(0, &mask)`), balancing worker threads dynamically across CPU 1, 2, and 3 to prevent CPU0 bottlenecks.
- **FIFO Underflow & Overflow Fast-Path (`nic/nic.c`)**:
  - Implemented instant hardware interrupt acknowledgement and fast-path clearing for `WASR_RX0_UNDER_FLOW`, `WASR_RX1_UNDER_FLOW`, and `WASR_TX1_OVER_FLOW`.
  - Prevents SDIO bus stalls and chip panic resets (`glResetTrigger`) during heavy bidirectional traffic floods.
- **Dynamic Hardware IRQ Balancing & RPS Rules**:
  - Bundled `/usr/lib/udev/wlan-irq-tune.sh` and `/etc/udev/rules.d/99-wlan-performance.rules`.
  - Automatically migrates SDIO hardware interrupts (`ffe03000.mmc`) to CPU 2 and 3 (`smp_affinity_list: 2,3`).
  - Activates Receive Packet Steering (RPS mask `e` / `0b1110`) on `wlan0` to offload TCP/IP network stack processing to CPU 1, 2, and 3.
- **Hard Dummy Bluetooth Driver Blacklist**:
  - Enforced `install btmtksdio /bin/true`, `install btmtk /bin/true`, and in-tree `mt76` driver blacklists in `/etc/modprobe.d/blacklist-mt7668-bluetooth.conf` to completely prevent SDIO bus collision on boot.
- **Automatic Firmware Backup & Clean Firmware Bundle**:
  - Bundled clean, verified firmware files in `system/lib/firmware/` (`EEPROM_MT7668.bin`, `TxPwrLimit_MT76x8.dat`, `WIFI_RAM_CODE_MT7668.bin`, `WIFI_RAM_CODE2_SDIO_MT7668.bin`, `mt7668_patch_e2_hdr.bin`, `wifi.cfg`).
  - Added automated preinst safety routine creating `/lib/firmware/backup_stock_mt7668/` before package extraction.
- **Modern Debian Packaging Architecture (`debian/`)**:
  - Standardized versioned `debian/` directory structure (`control`, `preinst`, `postinst`, `prerm`).
  - Automated DKMS self-healing in `postinst` (detects and cleans legacy versions, auto-rebuilds `modpost` if host glibc toolchain mismatches).
  - Automated CI/CD release workflow via GitHub Actions (`.github/workflows/release.yml`).

### Changed
- **Balanced Thermal Profile (`wifi.cfg`)**:
  - Fine-tuned queue loops (`HifTxLoop 16`, `OsTxLoop 8`) and disabled unnecessary VHT beamforming/STBC calculation for cooler daily operation (~53 °C).
- **DKMS Configuration (`dkms.conf`)**:
  - Upgraded `PACKAGE_VERSION` to `"2.0.0"`.
- **Kernel 6.8+ & Modern Upstream Compatibility**:
  - Updated `cfg80211_cac_event` signature handling in `os/linux/gl_p2p_kal.c` across Linux kernels (distinguishing 4-arg in 6.8+, 5-arg in 6.1..6.7, and 4-arg in 3.14..6.0).
  - Updated `cfg80211_ch_switch_notify` signature handling in `mgmt/p2p_func.c` to support puncturing bitmap parameters in Linux 6.8+ and 6.12+.
  - Safely guarded unexported `kallsyms_on_each_symbol` in `os/linux/gl_kal.c` on Linux 5.7+ when kernel `CONFIG_LIVEPATCH` is active.

### Removed
- Pruned obsolete and unused `.bak` files from source tree (`gl_init.c.bak`, `sdio.c.bak`).

---

## [1.0.3] - Upstream Baseline
- Fixed `mtk_cfg80211_get_station` signature and NULL pointer dereference.
- Clamped `CFG_TX_MAX_PKT_SIZE` to 1408 bytes to avoid SDIO DMA FIFO overflows on `meson-gx-mmc`.
- Suppressed `[wlan]` trace log spam (`DBG_DISABLE_ALL_LOG 1`).
- Added SDIO quiesce unbind service `mt7668-shutdown.service` for reliable warm reboots on FiberHome HG680-FJ.
- Added upstream Bluetooth module blacklist (`blacklist-mt7668-bluetooth.conf`).
