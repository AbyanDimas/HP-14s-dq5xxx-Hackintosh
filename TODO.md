# TODO & Follow-up Items (HP 14s-dq5xxx)

## 1. Sleep / DarkWake Power Drain Investigation (`hp14s`)
- **Observed (`2026-12-15` overnight log):**
  - Long sleep `06:12:54` → `14:46:23` (~8h 33m): battery dropped **`100% → 72%` (`-28%`)**.
  - `pmset -g log` recorded **`13` `DarkWake from Deep Idle [CDN] : due to RTC/Maintenance`** events (`07:38`, `08:13`, `08:46`, `09:01`, `09:13`, `09:14`, `10:15`, `11:14`, `11:16`, `12:17`, `13:18`, `13:28`, `14:19`) despite `TCPKeepAlive=disabled`.
  - Short clamshell sleep without DarkWake (`15:25:30` → `15:55:03`, ~30m) held `34% → 34%` (`WakeTime: 0.776 sec`).
- **Next Checks when `hp14s` is awake:**
  - Inspect `pmset -g`, `pmset -g sched`, `pmset -g log | grep -B1 -A2 "Wake Requests"` to identify the RTC alarm / `powerd` maintenance caller (`powernap`, `proximitywake`, `ttyskeepawake`, `com.apple.acmd.alarm`, or `CSPNEvaluation`).
  - Inspect `ioreg -r -c S0ixStandby` residency counters (`PC10` vs `SLP_S0`) and verify why `RTC/Maintenance` woke the machine repeatedly.

## 2. Bluetooth Daemon Faults (`ExcUserFault_bluetoothd`)
- **Observed:** Repeated `ExcUserFault_bluetoothd-2026-12-15-*.ips` entries in `/Library/Logs/DiagnosticReports/` (`Realtek USB 0bda:b00c` + `RealtekBluetoothFirmware` / `BlueToolFixup`).
- **Next Checks:** Inspect the `.ips` faulting thread/stack trace and test whether disabling/tuning BT power-management or BlueToolFixup properties resolves it.

## 3. Post-Reboot Non-Debug EFI Verification (`v4.3.0`)
- Confirm after next reboot of `hp14s`:
  - `-xeav1dbg` absent from `sysctl kern.bootargs`
  - `DebugEnhancer.kext` not loaded (`kextstat`)
  - `Misc.Debug` clean (`AppleDebug=False`, `ApplePanic=False`, `Target=0`, `DisplayLevel=0`)
  - `XeAV1Supported = Yes` and `VTIsHardwareDecodeSupported('av01') = 1` intact.

## 4. Video Codecs (`XeVPx` Standalone Migration — Done in `v1.2.0`)
- Migrated `AbyanDimas/XeVPx` (renamed from `XeVP9`, `v1.2.0`) to standalone `VTRegisterVideoDecoderWithInfo` architecture supporting both **VP9 (`'vp09'`) via Gen12 HCP** and **VP8 (`'vp08'`) via Gen12 MFX** (`XeVPx.bundle` + `XeVPxLdr` + `XeVPx.kext` + `.pkg` installer + CI).
- Replaced legacy `V9` / `desvio.py` / `G15VP9.conf` detours in `AppleIntelTGLGraphicsVADriver.bundle` (restored pristine Apple-signed bundle), removed `-wex-vp9`, and kept `VP9SigningAnchor.kext` for `HP14S VP9 Software Signing` across `XeAV1`, `XeVPx`, and `AppleIntelTGLGraphicsMTLDriver.bundle`.
