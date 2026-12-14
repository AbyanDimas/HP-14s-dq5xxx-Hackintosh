# Networking & Bluetooth Architecture (`RTL8822CE`)

Hardware on HP 14s-dq5xxx (Board `8A1F`):

| Function | Interface | Hardware ID | macOS Driver |
| :--- | :--- | :--- | :--- |
| **Wi-Fi (802.11ac)** | PCIe (`01:00.0`, RP `#9`) | `10ec:c822` (subsys `103c:85f7`) | `AirPort_RTW88.kext` (`2.0.0`, custom) |
| **Bluetooth (USB)** | USB Internal (`HS10`, `0x14a00000`) | `0bda:b00c` (`rtl8822cu_fw`) | `RealtekBluetoothFirmware` (`1.0.0`) + `BlueToolFixup` (`2.7.2`) |

`RealtekRTL8822C.kext` (`0.0.6`) remains in `EFI/OC/Kexts/` with `Enabled = False` only as an offline legacy fallback.

---

## 1. Required OpenCore Stack for `AirPort_RTW88`

On macOS Sonoma `14.8.9` (`23J631`), `AirPort_RTW88` attaches against the legacy `IO80211FamilyLegacy` stack rather than Sonoma's stock `IOSkywalkFamily`:

1. **`Kernel -> Block`**: `com.apple.iokit.IOSkywalkFamily` (`Enabled = True`)
2. **`Kernel -> Add`** (order matters):
   - `IOSkywalkFamily.kext` (`1.0`)
   - `IO80211FamilyLegacy.kext` (`1200.12.2b1`)
   - `AirPort_RTW88.kext` (`2.0.0`)

---

## 2. Why Source Pairing Matters (Fixing "Wi-Fi Enabled but No Network / No Scan")

A critical pitfall discovered while building `AirPort_RTW88`:

- **Broken combination (`1.9 MB` binary):** Compiling `AirPort_RTW88` against a newer upstream Linux `rtw88-stable` snapshot (`torvalds/linux 7.4-rc7`) compiles cleanly, loads the kext, and turns the Wi-Fi toggle ON in macOS, **but scanning returns 0 networks**. The scan request/channel-notify path does not match `AirPort_RTW88`'s firmware/mac80211 glue.
- **Working base (`1.6 MB` binary):** `AirPort_RTW88-Source.zip` paired with its matching `rtw88-stable` tree from [`xnoah222/Realtek-Airport-Family`](https://github.com/xnoah222/Realtek-Airport-Family) (`2.0.0`). Always build against that matched `rtw88-stable` snapshot rather than arbitrary kernel snapshots.

If Wi-Fi ever appears ON with zero SSIDs after updating `AirPort_RTW88.kext`, verify:
1. Binary size is `~1.6 MB` and matches the matched `rtw88-stable` base.
2. `ioreg -c AirportRTW88` shows `STA_V24_SCAN_COMPLETED = Yes`.
3. `IOSkywalkFamily` block + `IO80211FamilyLegacy` injection are active.

---

## 3. Custom Patches Applied in `AirPort_RTW88.kext` (`2.0.0`)

Installed binary SHA-256: `0c3a49e03a5d5fe8625d0245f4ba127ab84e227dd7bebc38d49c66ab16c4233f` (compared against pre-patch `2.0.1` backup `8d055a6b...`).

### 3.1 Real Sleep/Wake Radio & DMA Lifecycle
Base `AirPort_RTW88 2.0.0` exposes `quiesceForSystemSleep()` and `restoreAfterSystemWake()`:
- On sleep: cleanly shuts down radio/DMA (`PM_STATE = "off"`) instead of leaving PCIe rings and scan timers running across S0ix/Deep Idle.
- On wake: restores PCIe BAR state, runs `cmdPowerOn()`, re-enables interrupt handling, and posts `APPLE80211_M_POWER_CHANGED` so `airportd` auto-reconnects after lid open.
- Observed `ioreg -c AirportRTW88` telemetry post-wake:
  - `PM_REGISTERED = Yes`
  - `PM_STATE = "on"`
  - `PM_SLEEP_COUNT` / `PM_WAKE_COUNT` increment with `PM_LAST_SLEEP_RESULT = 0` (`kIOReturnSuccess`), `PM_LAST_WAKE_RESULT = 0`

### 3.2 Anti-Stuck Scan & `EBUSY (16)` Prevention
Previously (`8d055a6b...`), waking from sleep or moving away from an AP could leave `_scanInProgress = true` when an internal scan timed out without clearing state. Subsequent scans failed in `airportd` with:
```text
Apple80211Scan:1616 ifname['en0'], err[16], Apple80211Scan Failed
AUTO-JOIN: Scan FAILED (results=0, error=(16 '(null)'))
Failed to query current BSSID, returned error code -3903
```
Fix in `AirportRTW88.cpp`:
- On `SCAN_REQ`, `SCAN_REQ_MULTIPLE`, and `SCAN_RESULT`, check the actual state of `_ieee80211`.
- If `st.state != RTW88_STATE_SCANNING`, clear the stale `_scanInProgress` flag automatically instead of returning `EBUSY (16)`.
- When `CONNECTED` or `ASSOCIATING`, return cached scan results (`SCAN_DONE`) rather than sweeping all 39 channels mid-stream or throwing `EBUSY`.

### 3.3 Accurate & Live RSSI Indicator (`RTW88IEEE80211.cpp`)
- Restricts `rtw88StationSignal` `_rssi` updates strictly to frames originating from `_targetBSS.bssid` (preventing neighboring AP beacons on the same channel from corrupting signal bars).
- Smooths RSSI via EWMA: `(3 * old + new) / 4`.
- Emits `kRTW88EventRSSIChanged` (`APPLE80211_M_LINK_QUALITY`) whenever RSSI delta `>= 3 dBm` (throttled to max 1 event/sec).

### 3.4 Wi-Fi/BT Coexistence Isolation (`2.4 GHz` & `5 GHz`)
- Calls `rtw88_force_wifi_only()` (`rtwdev->efuse.btcoex = 0`) right after `rtw_core_init` in `RTW88PCIDevice::start()`, before `rtw_power_on()`.
- Reason: Realtek H2C/C2H BT-coex handshakes inside `rtw88` can stall the Best-Effort (BE) TX queue on `RTL8822CE` while USB Bluetooth (`0bda:b00c`) is driven separately by `RealtekBluetoothFirmware`.
- **Dual-band router note:** Because connected scans stay cache-only to avoid dropping active traffic, routers broadcasting a single shared SSID for both `2.4 GHz` and `5 GHz` can trigger macOS band-roam disconnects (`reason=0`, timeout `-3905`). Splitting router SSIDs (`SSID_2G` / `SSID_5G`) or preferring `5 GHz` avoids unnecessary 2.4 GHz co-channel interference alongside Bluetooth.

---

## 4. Bluetooth (`0bda:b00c`) Status

- Linux capture (`bt-dmesg.txt`) confirms internal USB combo BT loads `rtl_bt/rtl8822cu_fw.bin` and `rtl8822cu_config.bin` (`hci_ver=0a hci_rev=000c lmp_subver=8822`).
- In macOS, `USBMap.kext` exposes `HS10`, and NVRAM sets:
  - `bluetoothExternalDongleFailed = <00>`
  - `bluetoothHostControllerSwitchBehavior = always`
  - `bluetoothInternalControllerInfo = <00000000 00000000 00000000 0000>`
- `boot-args` includes `-btlfxboardid -btlfxallowanyaddr`.
- Firmware upload succeeds (`RealtekFirmwareLoaded`), **but internal RF scanning/pairing on `0bda:b00c` in macOS is unreliable/non-functional in practice** due to controller/stack limitations; an external USB Bluetooth dongle works if Bluetooth audio/peripherals are required.
