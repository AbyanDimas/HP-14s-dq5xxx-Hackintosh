# Post-Install Packages and Notes

Steps and companion files used after installing macOS Sonoma 14.8.9 (23J631) on HP 14s-dq5xxx (Board 8A1F, BIOS F.22).

## Folder layout

- [README.md](README.md): this guide
- [restore-after-update.sh](restore-after-update.sh): re-applies VoltageShift LaunchDaemon (with local IOPlatformUUID) and pmset flags after macOS updates
- [VoltageShift/apply_power.sh](VoltageShift/apply_power.sh): clears BD PROCHOT bit 0 on MSR 0x1fc and switches PL1/PL2 + turbo based on Low Power Mode
- [VoltageShift/com.hp14s.voltageshift.power.plist](VoltageShift/com.hp14s.voltageshift.power.plist): LaunchDaemon schedule (boot, every 300 s, and PowerManagement plist updates)
- [MetalDriver/patch_mtl_compute.sh](MetalDriver/patch_mtl_compute.sh): optional binary + Info.plist compute fixes for AppleIntelTGLGraphicsMTLDriver 16.0.32
- [HP14SAudioTapFix/](HP14SAudioTapFix/README.md): Lilu plugin source keeping AppleHDA virtual loopback tap aligned to 48 kHz
- [Discord/settings.json](Discord/settings.json): fallback Discord config with hardware acceleration disabled

## 1. WhateverXe-Graphics, XeAV1, and XeVPx

Prerequisites already set in [EFI/OC/config.plist](../EFI/OC/config.plist):
- csr-active-config = 03080000
- SecureBootModel = Disabled
- AMFIAnchor 0.1.2, AMFIAnchorInjector 1.0.0 (b00t0x), and VP9SigningAnchor 1.0.0 (hp14s-vp9)

Install [WhateverXe-Graphics-0.4.6.pkg](https://github.com/b00t0x/WhateverXe-Graphics/releases) (upgraded from 0.4.4.pkg). It places:
- /Library/Extensions: AppleIntelTGLCompat.kext (0.8.1), AppleIntelTGLGraphics.kext, AppleIntelTGLGraphicsFramebuffer.kext
- /Library/GPUBundles: GL, MTL (16.0.32), VA (16.0.32), XeCompilerAdapter, and XeOpenCL bundles

Approve extension loading if prompted, rebuild kernel collection if required, and reboot.

Hardware AV1 (av01) and VP9/VP8 (vp09/vp08) VideoToolbox decode:
- [XeAV1](https://github.com/AbyanDimas/XeAV1) (XeAV1.kext 1.0.5 in EFI + /Library/GPUBundles/XeAV1.bundle rebuilt 2026-12-25, bundle SHA-256 5cdf1dd4bc49004aa85652f043a71d0effb59f36613cbdc089d9a77c7ab12cfc)
- [XeVPx](https://github.com/AbyanDimas/XeVPx) (XeVPx.kext 1.2.2 in EFI + /Library/GPUBundles/XeVPx.bundle rebuilt 2026-12-25, bundle SHA-256 4b64f51fb3da71337d9e4d7a2d581c635ebc44f788fcd9a19cb0989cd078ee3f)

The Dec 25 bundle rebuilds add 128-byte pitch alignment, deferred IOObjectRelease(svc), the AV1 signed shift UB fix, and the VP8 KfYModeProb/KfUVModeProb fix (details in [docs/graphics.md](../docs/graphics.md)).

## 2. MetalDriver compute fixes (MetalDriver/patch_mtl_compute.sh)

Patches /Library/GPUBundles/AppleIntelTGLGraphicsMTLDriver.bundle (16.0.32) for CAT faults and out-of-order MPS compute dispatch issues (from b00t0x/WhateverXe#331 and rodgod-rr/WhateverXe-Graphics):
1. btprefetch (0x39048): 49bb1f00ffffffff0000 -> 49bb0000ffffffff0000 (sets Binding Table Entry Count 31 -> 0)
2. sba3d + sbainval (Wa_1607854226 at 0x378a5, 0x3795f, 0x38e26, 0x38e28): emits compute STATE_BASE_ADDRESS in 3D mode with PIPE_CONTROL state cache invalidation
3. wino16-sel (0x597fc): 02ffffff33ffffff -> cafeffffcafeffff (disables broken fused Winograd fp16 variants while keeping fp32)
4. Info.plist: sets MPSIntelPluginFeatureList:MPSIntelOutOfOrderDispatchEnable to 0

Backup is saved to /Library/HP14S-MTL-backup. Existing @loader_path/{XeAV1Ldr,XeVPxLdr} load commands are preserved, and the bundle is re-signed with SIGN_IDENTITY (default: HP14S VP9 Software Signing, searched in the calling user's login keychain when run via sudo).

```sh
# Check current patch status
./Post-Install/MetalDriver/patch_mtl_compute.sh status

# Apply (requires local signing identity matching VP9SigningAnchor.kext)
sudo ./Post-Install/MetalDriver/patch_mtl_compute.sh apply

# Restore pre-patch backup
sudo ./Post-Install/MetalDriver/patch_mtl_compute.sh remove
```

## 3. VADriver leak fix (VALeakFix)

Source and full writeup live in [docs/drafts/VALeakFix.c](../docs/drafts/VALeakFix.c) and [docs/drafts/vadriver-leak-fix.md](../docs/drafts/vadriver-leak-fix.md).

AppleIntelTGLGraphicsVADriver 16.0.32 (stock SHA-256 c7bdb82ebca8796d0cb92672858651b2534146a8d44349c6faa3643446483d00) leaks IGAccelSharedUserClient across 4 wrapper destructors (H264, MPEG4VC1, MPEG2, cap20) and an HEVC surface (dec+0x5250 when dec+0xbae == 0), which eventually stalls Finder, Preview, and IntelAccelerator (kIOServiceBusyMax = 1024).

Installation summary on HP 14s (2026-12-29):
- Backup: /Library/VALeakFix-backup/AppleIntelTGLGraphicsVADriver.bundle
- Builds VALeakFix.dylib (install_name @loader_path/VALeakFix) into Contents/MacOS/VALeakFix (root:wheel, 0755)
- Adds LC_LOAD_DYLIB @loader_path/VALeakFix into Contents/MacOS/P (ncmds 22 -> 23)
- Leaves TGLVA untouched (byte-identical) and VADriver __DATA[0x761f00:+0xbb0] intact
- Signed ad-hoc (codesign -f -s -)
- Runtime env vars: VALEAKFIX_DISABLE=1 disables patching; VALEAKFIX_LOG=1 logs patch/cleanup events to stderr

```sh
# Build VALeakFix.dylib from repo root
clang -arch x86_64 -dynamiclib -O2 -Wall -Wextra -Werror \
  -install_name @loader_path/VALeakFix \
  -o VALeakFix.dylib docs/drafts/VALeakFix.c

# Rollback to backup
sudo rm -rf /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle && \
sudo cp -Rp /Library/VALeakFix-backup/AppleIntelTGLGraphicsVADriver.bundle \
  /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle && \
sudo killall VTDecoderXPCService
```

## 4. Audio and internal mic companions

- TGLDmic.driver (internal DMIC HAL plugin): download from [AbyanDimas/TGLDmic-Enhanced v0.5.6-hp14s](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.6-hp14s) and install to /Library/Audio/Plug-Ins/HAL/TGLDmic.driver (pairs with EFI/OC/Kexts/TGLDmic.kext 0.5.6, SHA-256 51b630756080e01bac0764eeedd54235ff5ad832fc2504f5d97933bcac4294fb; driver SHA-256 b294c6dcff931a82dbdf139519e4b190af721e2fdf0f1e2b0548facb93787025).
- HP14SAudioTapFix 1.0.0: keeps AppleHDA's virtual loopback tap stream aligned to 48 kHz for VoiceProcessorV3 calls (see [HP14SAudioTapFix/README.md](HP14SAudioTapFix/README.md)). Kext is already loaded in EFI at Kernel -> Add[21] (MinKernel 23.0.0, SHA-256 594b25d53dac93893d46f5332aed4ee6b0fd0ba4e99f3b57f6df4c3bd9c4e451); source and host test live in Post-Install/HP14SAudioTapFix/.

## 5. Power Management (pmset)

Avoids hourly darkwakes and wake timer drain on S0ix Modern Standby:

```sh
sudo pmset -a hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1 displaysleep 0
sudo pmset -b lowpowermode 1 lessbright 1 displaysleep 5
```

hibernatemode 0 matches -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells (see [docs/sleep-power-thermal.md](../docs/sleep-power-thermal.md)).

## 6. VoltageShift

Install [VoltageShift](https://github.com/sicreative/VoltageShift) (VoltageShift.kext 1.24 and voltageshift CLI v1.25) under /Library/Application Support/VoltageShift/.

What the included files do:
- [VoltageShift/apply_power.sh](VoltageShift/apply_power.sh):
  - Loads /Library/Application Support/VoltageShift/VoltageShift.kext if not already loaded.
  - Writes MSR 0x1fc = 0x00fc005a (clears BD PROCHOT bit 0 so EC/charger thermal spikes do not clamp CPU frequency to 400 MHz).
  - Reads pmset -g lowpowermode: sets turbo 0 and PL1/PL2 12W/18W when Low Power Mode = 1, or turbo 1 and PL1/PL2 20W/30W otherwise.
- [VoltageShift/com.hp14s.voltageshift.power.plist](VoltageShift/com.hp14s.voltageshift.power.plist):
  - Runs apply_power.sh at load (RunAtLoad = true), every 300 s (StartInterval = 300, ThrottleInterval = 1), and whenever /Library/Preferences/com.apple.PowerManagement.<YOUR-HARDWARE-UUID>.plist changes.
  - Logs stdout and stderr to /var/log/hp14s-power.log.
- [restore-after-update.sh](restore-after-update.sh):
  - If /Library/Application Support/VoltageShift exists, copies apply_power.sh (root:wheel, +x), substitutes <YOUR-HARDWARE-UUID> with your live IOPlatformUUID, installs the LaunchDaemon (root:wheel, 644), reloads it via launchctl bootout/bootstrap, and re-applies the pmset profile above.

```sh
# Install / refresh LaunchDaemon and pmset settings
./Post-Install/restore-after-update.sh

# Check LaunchDaemon status, logs, and pmset state
sudo launchctl print system/com.hp14s.voltageshift.power
tail -n 20 /var/log/hp14s-power.log
pmset -g
```

## 7. Apps

- Discord: with WhateverXe 0.9.2 patches (TGLCodechalPitchFix, TGLContextTeardownBarrier, -wex-d13-sleep-wells), Metal/H.264 work normally. If long screenshare calls hit instability, copy [Discord/settings.json](Discord/settings.json) (sets enableHardwareAcceleration = false, SKIP_HOST_UPDATE = true, offloadAdmControls = true, DESKTOP_TTI_HTTP_CDT = true, DESKTOP_PERF_KEEP_RENDERER_LOG_FILE_OPEN = true) to ~/Library/Application Support/discord/settings.json.
- Legacy Wi-Fi tray app: [RealtekRTL8822CMenu](https://github.com/xnoah222/RealtekRTL8822C/releases) (0.0.6) is only needed if switching back to disabled RealtekRTL8822C.kext. AirPortRTW uses the native macOS Wi-Fi menu.

## 8. After a macOS update

For the full pre-update backup, major upgrade checklist, verification commands, and git clone commands for all repos/forks, see [Update-OS/README.md](../Update-OS/README.md).

1. Run ./Post-Install/restore-after-update.sh to restore the VoltageShift LaunchDaemon and pmset settings.
2. Check whether /Library/Extensions and /Library/GPUBundles still have WhateverXe-Graphics-0.4.6.pkg; reinstall the pkg if wiped.
3. Verify patched bundles if reinstalled:
   - Run ./Post-Install/MetalDriver/patch_mtl_compute.sh status
   - Confirm /Library/GPUBundles/XeAV1.bundle, XeVPx.bundle, and /Library/Audio/Plug-Ins/HAL/TGLDmic.driver are present
   - Re-apply VALeakFix if AppleIntelTGLGraphicsVADriver.bundle was overwritten
