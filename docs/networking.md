# Networking & Bluetooth (RTL8822CE)

Wi-Fi (PCIe 01:00.0, 10ec:c822, subsys 103c:85f7) runs on a custom build of [AirPort_RTW88 2.0.0](https://github.com/AbyanDimas/Realtek-AirPort-Family/releases/tag/v2.0.0-hp14s) (SHA-256 `0084245aac8cb2ff45b7f2de9714a75f9beb34dc7dc88dfcac201dd022da162a`).
USB Bluetooth (0bda:b00c on HS10) uses RealtekBluetoothFirmware 1.0.0 + custom-patched BlueToolFixup 2.7.2 (SHA-256 `27bc63299a764081f9228889fd570bacb214ce8abf5ed5ae92c654bb0a15cb3f`).

`RealtekRTL8822C.kext` (0.0.6) stays in EFI/OC/Kexts disabled (`Enabled = False`) only as an offline fallback from v1/v2.

## OpenCore Requirements on Sonoma

`Kernel -> Block` must block Apple's stock `com.apple.iokit.IOSkywalkFamily`, and `Kernel -> Add` must inject in order:
1. IOSkywalkFamily.kext (1.0)
2. IO80211FamilyLegacy.kext (1200.12.2b1)
3. AirPort_RTW88.kext (2.0.0)

## Why Building Against the Matched Source Tree Matters

If Wi-Fi toggles on in macOS after updating AirPort_RTW88 but scans return zero SSIDs:
* Compiling against a newer Linux kernel snapshot such as `torvalds/linux 7.4-rc7` compiles cleanly (~1.9 MB binary) and turns the interface on, but the scan path fails to report any APs.
* Always build against the paired `rtw88-stable` snapshot bundled in `xnoah222/Realtek-AirPort-Family` (`AirPort_RTW88-Source.zip`, ~1.6 MB binary) so scan events and firmware state line up.
* After boot, `ioreg -c AirportRTW88` should report `STA_V24_SCAN_COMPLETED = Yes`.

## Patches Applied in AirPort_RTW88 2.0.0

Diff stored in [AbyanDimas/Realtek-AirPort-Family](https://github.com/AbyanDimas/Realtek-AirPort-Family) (`patches/hp14s-airport-rtw88.patch`):

1. **Sleep/wake hooks (from 2.0.0 base):** `quiesceForSystemSleep()` powers down radio/DMA cleanly on sleep (`PM_STATE = "off"`) and `restoreAfterSystemWake()` restores PCIe BAR, runs `cmdPowerOn()`, and notifies `airportd` on lid open (`PM_SLEEP_COUNT` / `PM_WAKE_COUNT`, `PM_LAST_SLEEP_RESULT = 0`, `PM_LAST_WAKE_RESULT = 0`).
2. **Stuck scan / EBUSY (err 16) fix (`AirportRTW88.cpp`):** Previously `_scanInProgress` could stay stuck `true` after wake or roaming, flooding `airportd` with `Apple80211Scan err[16]` and error `-3903`. Now `SCAN_REQ`, `SCAN_REQ_MULTIPLE`, and `SCAN_RESULT` check `_ieee80211` state first and clear stale `_scanInProgress` if no longer `RTW88_STATE_SCANNING`. Connected scans return cached results instead of sweeping 39 channels mid-stream.
3. **RSSI accuracy & updates (`RTW88IEEE80211.cpp` / `.hpp`):** Restricts `_rssi` updates to packets from `_targetBSS.bssid`, smooths with EWMA `(3 * old + new) / 4`, and fires `kRTW88EventRSSIChanged` (`APPLE80211_M_LINK_QUALITY`) on >= 3 dBm changes (max once per second).
4. **BT coex isolation:** `rtw88_force_wifi_only()` (`efuse.btcoex = 0`) keeps `rtw88` from waiting on BT H2C messages and wedging Best-Effort TX while USB Bluetooth runs separately.

Note for dual-band routers sharing a single SSID on 2.4 GHz and 5 GHz: macOS auto-roam between bands can still hit timeout `-3905` when switching mid-stream. Splitting 2.4 GHz and 5 GHz SSIDs or staying on 5 GHz avoids that and keeps 2.4 GHz free of BT interference.

## Bluetooth (0bda:b00c) Status

Linux (`bt-dmesg.txt`) loads `rtl_bt/rtl8822cu_fw.bin` cleanly. In macOS, HS10 is mapped via USBMap.kext with `-btlfxboardid -btlfxallowanyaddr`, `bluetoothExternalDongleFailed` in NVRAM Delete, and standard NVRAM Bluetooth keys.
* Custom `BlueToolFixup 2.7.2` clamps the drain-voice `fAudioBytesOutstanding (+0xea)` underflow during SCO/HFP headset mic streaming (`CVSD 8000 Hz`, `ge_buf: 36,928 -> 0`, `Input Decode 0B: 10,575 -> 11` out of `21,069` packets on `realme Buds Air8`), keeping internal `TGLDmic` untouched.
