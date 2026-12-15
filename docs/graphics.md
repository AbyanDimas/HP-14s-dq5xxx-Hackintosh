# Graphics, VideoToolbox & Metal (Intel UHD 8086:46b3)

Hardware: Intel UHD Graphics `8086:46b3` (rev `0x0c`, Alder Lake-U 64 EU), eDP `1920x1080` panel scaled `1600x900 @ 60.00Hz` + external HDMI video output, Metal 2, 1536 MB VRAM.
Kext: custom `WhateverXe 0.9.0` (SHA-256 `c674fe93656fa9b121972c761d4f1f7bb746a3675b5b68a4a1ec9303db98a04c`, commit `accb891`) + `XeAV1.kext 1.0.0` + `XeVP9.kext 1.1.0` + `VP9SigningAnchor.kext 1.0.0` + `WhateverXe-Graphics-0.4.6.pkg`.

Framebuffer properties on `PciRoot(0x0)/Pci(0x2,0x0)`:
`framebuffer-patch-enable = 01000000`, `framebuffer-stolenmem = 0000c003`.

Active graphics boot-args:
`-allow3d -disablegfxfirmware -igfxdvmt -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells`

## Patches in WhateverXe 0.9.0

1. **CSB12-intake no-op fix (`kern_xe.cpp`):** Hardware CSB entries can report a non-zero same-context completion (`away == to && !away.idle() && !newQueue && detail == 0 && raw != 0`), which stock validation treated as fatal (`CSB12-intake error=4`). This patch consumes that case cleanly without panicking.
2. **TGLCodechalPitchFix (`kern_xe.cpp`, #235):** `AppleIntelTGLGraphicsVADriver` double-applies `SurfacePitch` in `DW2[20:3]` before `IGAccelVideoContext::patch_codechal_command_buffer` (`0x77a6e`), causing H.264 sharescreen corruption, bitrate overshoot, and `.gpuRestart`. `installTGLCodechalPitchFix` masks `entry[2] &= 0xFFE00007U` beforehand.
3. **TGLContextTeardownBarrier (`kern_tgl_context_teardown.hpp`, #62):** Waits for in-flight post-sync writes before `IGHardwareContext::free` (`0x7C5D8`) and `IGAccelTask::free` (`0x7D4A`) release GPU memory, avoiding WebRTC video teardown `.gpuRestart` loops (Chrome, Meet, Discord).
4. **Display13 S0ix sleep wells (`kern_display13_sleep_wells.hpp`, #299):** Enabled via `-wex-d13-sleep-wells` for clean wake/CSB recovery across Deep Idle (`coolchenK` branch ports).
5. **External HDMI Video Fix — Display13 DBuf/WM/MBUS (#297) & HDMI 8bpc EDID (#268):** Fixes severe external HDMI hotplug glitching/corruption on Alder Lake Display13 (`kern_display13_dbuf.hpp`, `kern_display13_wm.hpp`, `kern_display13_fb_memory.hpp`, `kern_hdmi_edid.hpp`, `kern_display13_power.hpp`), aligning DBuf/watermark/MBUS allocation and clamping HDMI EDID pixel formats cleanly to 8bpc.
6. **Standalone Hardware VP9 & VP8 Decode ([AbyanDimas/XeVP9](https://github.com/AbyanDimas/XeVP9) `v1.1.0`):** Registers `'vp09'` (VP9 Profile 0 8-bit & Profile 2 10-bit via Gen12 HCP VDBOX) and `'vp08'` (VP8 8-bit via Gen12 MFX VDBOX) directly via `VTRegisterVideoDecoderWithInfo` (`XeVP9.bundle` + `XeVP9Ldr` chained cleanly on `AppleIntelTGLGraphicsMTLDriver.bundle` alongside `XeAV1Ldr`), keeping `AppleIntelTGLGraphicsVADriver.bundle` pristine Apple-signed and removing the legacy `-wex-vp9` / `desvio.py` / `G15VP9.conf` detour. `VP9SigningAnchor.kext` (`com.hp14s.VP9SigningAnchor`) continues anchoring `HP14S VP9 Software Signing` alongside `b00t0x`.
7. **Native `EnableMultiContext = 1` (`-wex-noccs` removed):** Keeping `-wex-noccs` forced compute shaders (such as `mediaanalysisd` `GPGPU_WALKER`) onto `RCS` (`PRB0`) instead of `CCS`. When entering `darkwakelinger` from a Discord video call followed by a `NotificationCenter` `DisplayWake`, `RCS` hung (`INSTDONE_1 = 0xffdfffff`, `Darkwake Exit Failure`). Removing `-wex-noccs` keeps `EnableMultiContext = 1` and eliminates the sleep/wake blackscreen.

## Required Workaround (-nodisplaysleepDC6 dc6config=0)

Keep `-nodisplaysleepDC6 dc6config=0` in `boot-args`. Without DMC firmware on Alder Lake, letting display DC6 engage triggers an `EL-null` kernel panic during display power transitions or sleep. `-noDC9` is no longer needed with `-wex-d13-sleep-wells` active.

## Codec Support & Known Issues

* H.264 & HEVC: hardware encode (H.264) and decode (H.264/HEVC) work via pristine `AppleIntelTGLGraphicsVADriver`
* VP9 (`'vp09'`): hardware decode (Profile 0 8-bit & Profile 2 10-bit `P010`) enabled via standalone [AbyanDimas/XeVP9](https://github.com/AbyanDimas/XeVP9) (`XeVP9.kext` + `XeVP9.bundle` + `XeVP9Ldr`, `XeVP9-v1.1.0-macOS.pkg`) using Gen12 HCP VDBOX (`IGAccelVideoContextMedia` `0x101`)
* VP8 (`'vp08'`): hardware decode (8-bit `'420v'`) enabled via standalone [AbyanDimas/XeVP9](https://github.com/AbyanDimas/XeVP9) (`v1.1.0`) using Gen12 MFX VDBOX (`IGAccelVideoContextMedia` `0x101`)
* AV1 (`'av01'`): hardware decode enabled via [AbyanDimas/XeAV1](https://github.com/AbyanDimas/XeAV1) (`XeAV1.kext` + `XeAV1.bundle` + `XeAV1Ldr` installed by `XeAV1-v1.0.3-macOS.pkg`) using Gen12 AVP VDBOX (`IGAccelVideoContextMedia` `0x101`)
* External HDMI Video: works cleanly on hotplug without glitching
* External HDMI Audio: currently disabled/reverted to draft (`-wex-hdmi-audio` removed) to preserve internal ALC236 audio stability; see [docs/drafts/hdmi-audio.md](drafts/hdmi-audio.md)
* `MTLCompilerService` sandbox denies on `/Library/GPUBundles/XeCompilerAdapter.bundle` in syslog are harmless

## Expected `ioreg` Verification

Expected `ioreg` properties after boot (`ioreg -lw0 | grep -E "TGL|WEX|EnableMultiContext|XeAV1|XeVP9|LoadedAnchors"`):
* `TGLVDEncReady = Yes`
* `TGLCodechalPitchFixReady = Yes`
* `TGLContextTeardownBarrierReady = Yes`
* `TGLCSB12Routed = Yes`
* `WEXDisplay13SleepWellsReady = Yes`
* `EnableMultiContext = 1`
* `XeAV1Supported = Yes`
* `XeVP9Supported = Yes`
* `LoadedAnchors` includes both `"b00t0x"` and `"hp14s-vp9"`
