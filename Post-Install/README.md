# Post-Install Packages & Notes

Steps needed after installing macOS Sonoma 14.8.9 (23J631).

## 1. WhateverXe-Graphics, XeAV1, XeVPx and VALeakFix
Installed [WhateverXe-Graphics-0.4.6.pkg](https://github.com/b00t0x/WhateverXe-Graphics/releases) (upgraded from initial 0.4.4.pkg).
Places `AppleIntelTGLCompat.kext`, `AppleIntelTGLGraphics.kext`, and `AppleIntelTGLGraphicsFramebuffer.kext` under `/Library/Extensions`, plus the GL/MTL/VA/XeCompilerAdapter/XeOpenCL bundles under `/Library/GPUBundles`.

Hardware AV1 (`'av01'`) and VP9/VP8 (`'vp09'`/`'vp08'`) decode:
* [XeAV1](https://github.com/AbyanDimas/XeAV1) (`XeAV1.kext 1.0.5` + `XeAV1.bundle`, upgraded on 2026-12-25) registers `'av01'` via VideoToolbox.
* [XeVPx](https://github.com/AbyanDimas/XeVPx) (`XeVPx.kext 1.2.2` + `XeVPx.bundle`, upgraded on 2026-12-25) registers `'vp09'` and `'vp08'` via VideoToolbox (replaced the old `V9` / `G15VP9.conf` / `-wex-vp9` setup).
* `EFI/OC/Kexts/VP9SigningAnchor.kext` loads the `hp14s-vp9` AMFI signing anchor alongside `b00t0x`.
* `AppleIntelTGLGraphicsVADriver.bundle` also carries `VALeakFix` (see [docs/drafts/vadriver-leak-fix.md](../docs/drafts/vadriver-leak-fix.md) and [docs/graphics.md](../docs/graphics.md)).

Requires csr-active-config `03080000`, SecureBootModel `Disabled`, AMFIAnchor 0.1.2, and AMFIAnchorInjector 1.0.0. Approve extension loading / rebuild kernel collection and reboot.

Optional HAL companion for internal mic: copy `TGLDmic.driver` from [AbyanDimas/TGLDmic-Enhanced](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.6-hp14s) into `/Library/Audio/Plug-Ins/HAL/`.

For call echo-cancellation tap alignment (`HP14SAudioTapFix`), see [HP14SAudioTapFix/README.md](HP14SAudioTapFix/README.md).

## 2. Power Management (pmset)
Avoids hourly darkwakes and wake timer battery drain:
```bash
sudo pmset -a hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1 displaysleep 0
sudo pmset -b lowpowermode 1 lessbright 1 displaysleep 5
```
`hibernatemode 0` is used while running with `-nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells` (see [docs/sleep-power-thermal.md](../docs/sleep-power-thermal.md)).

## 3. VoltageShift
[VoltageShift](https://github.com/sicreative/VoltageShift) (VoltageShift.kext 1.24, voltageshift v1.25) installed under `/Library/Application Support/VoltageShift/`.

Included in this folder:
* `VoltageShift/apply_power.sh`: sets turbo=1 and PL1/PL2 20W/30W on AC, or turbo=0 and PL1/PL2 12W/18W when Low Power Mode is active
* `VoltageShift/com.hp14s.voltageshift.power.plist`: LaunchDaemon running at boot, every 300s, and on PowerManagement plist changes
* `restore-after-update.sh`: installs the script, patches `<YOUR-HARDWARE-UUID>` with your IOPlatformUUID, reloads the LaunchDaemon, and re-applies pmset settings after macOS updates

## 4. Apps
* Discord: with WhateverXe 0.9.2 patches (`TGLCodechalPitchFix`, `TGLContextTeardownBarrier`, `-wex-d13-sleep-wells`), Metal/H.264 work well. If long sharescreen calls hit instability, copy `Discord/settings.json` (`"enableHardwareAcceleration": false`, `"SKIP_HOST_UPDATE": true`) to `~/Library/Application Support/discord/settings.json`.
* Legacy Wi-Fi tray app: [RealtekRTL8822CMenu](https://github.com/xnoah222/RealtekRTL8822C/releases) (0.0.6) is only needed if switching back to the disabled RealtekRTL8822C.kext. AirPortRTW uses native macOS Wi-Fi UI directly.
