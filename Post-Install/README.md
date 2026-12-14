# Post-Install Packages & Configuration Notes

Items required after booting macOS Sonoma `14.8.9` (`23J631`) with OpenCore `1.0.8`:

## 1. Graphics Userspace & Kext Bundle (`WhateverXe-Graphics`)

- **Package:** `WhateverXe-Graphics-0.4.6.pkg` (initially installed with `0.4.4`, then upgraded to `0.4.6`)
- **Installed destinations:**
  - `/Library/Extensions/`:
    - `AppleIntelTGLCompat.kext`
    - `AppleIntelTGLGraphics.kext`
    - `AppleIntelTGLGraphicsFramebuffer.kext`
  - `/Library/GPUBundles/`:
    - `AppleIntelTGLGraphicsGLDriver.bundle`
    - `AppleIntelTGLGraphicsMTLDriver.bundle`
    - `AppleIntelTGLGraphicsVADriver.bundle`
    - `XeCompilerAdapter.bundle`
    - `XeOpenCL`
- **SIP / AMFI requirement:** `csr-active-config` = `03080000`, `SecureBootModel` = `Disabled`, plus `AMFIAnchor.kext` (`0.1.2`) and `AMFIAnchorInjector.kext` (`1.0.0`). After installing `WhateverXe-Graphics`, rebuild the kernel collection (`kmutil` / System Settings approval) and reboot.

## 2. Power Management (`pmset`)

Configured for predictable sleep behavior without hourly DarkWakes or power drain from wake timers:

```bash
sudo pmset -a hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1 displaysleep 0
sudo pmset -b lowpowermode 1 lessbright 1 displaysleep 5
```

Note on S0ix / hibernation: `hibernatemode 0` is currently used because Alder Lake runs without DMC firmware under `-nodisplaysleepDC6 -noDC9 dc6config=0` (see [docs/sleep-power-thermal.md](../docs/sleep-power-thermal.md)).

## 3. CPU Power & Thermal Envelope (`VoltageShift`)

- **Installed binaries:** `/Library/Application Support/VoltageShift/VoltageShift.kext` (`1.24`), `voltageshift` (`v1.25`)
- **LaunchDaemon & script:** included in `Post-Install/VoltageShift/`
  - AC / balanced mode: `turbo 1`, `power 20 30` (`PL1 = 20W`, `PL2 = 30W`)
  - Low Power Mode (`lowpowermode = 1`): `turbo 0`, `power 12 18`
  - Before installing `com.hp14s.voltageshift.power.plist` to `/Library/LaunchDaemons/`, replace `<YOUR-HARDWARE-UUID>` in `WatchPaths` with the machine Hardware UUID from `ioreg -rd1 -c IOPlatformExpertDevice | grep IOPlatformUUID`.

## 4. App Notes (Discord / Chrome / WebRTC)

- **Discord Hardware Acceleration:** With the custom-patched `WhateverXe 0.8.7` (`TGLCodechalPitchFix`, `TGLContextTeardownBarrier`, `-wex-noccs`), Metal acceleration and H.264 VideoToolbox encoding are functional. If extended WebRTC sharescreen sessions cause stalls or `.gpuRestart`, set `"enableHardwareAcceleration": false` (and `"SKIP_HOST_UPDATE": true`) in Discord `settings.json` as a safe fallback.
- **Legacy Wi-Fi Fallback:** `RealtekRTL8822CMenu.app` is only used if falling back to the disabled `RealtekRTL8822C.kext` (`0.0.6`) USB-style NCM/network wrapper. With `AirPort_RTW88.kext` (`2.0.0`) active, native macOS Control Center Wi-Fi (`en0`) works directly without a third-party menu bar app.
