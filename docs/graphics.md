# Graphics, VideoToolbox & Metal (Intel UHD 8086:46b3)

Hardware: Intel UHD Graphics `8086:46b3` (rev `0x0c`, Alder Lake-U 64 EU), eDP `1920x1080` panel scaled `1600x900 @ 60.00Hz`, Metal 2, 1536 MB VRAM.
Kext: custom [WhateverXe 0.8.7](https://github.com/AbyanDimas/WhateverXe/releases/tag/v0.8.7-hp14s) (SHA-256 `2c93253008e8efe37cc4ccd4c9a2f2f3884d8ca269ae86dbf38687519f09f509`) + `WhateverXe-Graphics-0.4.6.pkg`.

Framebuffer properties on `PciRoot(0x0)/Pci(0x2,0x0)`:
`framebuffer-patch-enable = 01000000`, `framebuffer-stolenmem = 0000c003`.

Active graphics boot-args:
`-allow3d -disablegfxfirmware -igfxdvmt -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells`

## Patches in WhateverXe 0.8.7

1. **CSB12-intake no-op fix (`kern_xe.cpp`):** Hardware CSB entries can report a non-zero same-context completion (`away == to && !away.idle() && !newQueue && detail == 0 && raw != 0`), which stock validation treated as fatal (`CSB12-intake error=4`). This patch consumes that case cleanly without panicking.
2. **TGLCodechalPitchFix (`kern_xe.cpp`, #235):** `AppleIntelTGLGraphicsVADriver` double-applies `SurfacePitch` in `DW2[20:3]` before `IGAccelVideoContext::patch_codechal_command_buffer` (`0x77a6e`), causing H.264 sharescreen corruption, bitrate overshoot, and `.gpuRestart`. `installTGLCodechalPitchFix` masks `entry[2] &= 0xFFE00007U` beforehand. Verified H.264 RealTime encode (`HW=1`, 1080p ~823 B/frame, 4K ~1591 B/frame) and HW decode (`H264_HW_DECODE=1`, `HEVC_HW_DECODE=1`).
3. **TGLContextTeardownBarrier (`kern_tgl_context_teardown.hpp`, #62):** Waits for in-flight post-sync writes before `IGHardwareContext::free` (`0x7C5D8`) and `IGAccelTask::free` (`0x7D4A`) release GPU memory, avoiding WebRTC video teardown `.gpuRestart` loops (Chrome, Meet, Discord).
4. **Display13 S0ix sleep wells & DBUF (`kern_display13_sleep_wells.hpp`, #299):** Enabled via `-wex-d13-sleep-wells` for clean wake/CSB recovery across Deep Idle (`coolchenK` branch ports).
5. **Native `EnableMultiContext = 1` (`-wex-noccs` removed):** Keeping `-wex-noccs` forced compute shaders (such as `mediaanalysisd` `GPGPU_WALKER`) onto `RCS` (`PRB0`) instead of `CCS`. When entering `darkwakelinger` from a Discord video call followed by a `NotificationCenter` `DisplayWake`, `RCS` hung (`INSTDONE_1 = 0xffdfffff`, `Darkwake Exit Failure`). Removing `-wex-noccs` keeps `EnableMultiContext = 1` and eliminates the sleep/wake blackscreen.

## Required Workaround (-nodisplaysleepDC6 dc6config=0)

Keep `-nodisplaysleepDC6 dc6config=0` in `boot-args`. Without DMC firmware on Alder Lake, letting display DC6 engage triggers an `EL-null` kernel panic during display power transitions or sleep. `-noDC9` is no longer needed with `-wex-d13-sleep-wells` active.

## Codec Support & Known Issues

* H.264 & HEVC: hardware encode (H.264) and decode (H.264/HEVC) work via AppleIntelTGLGraphicsVADriver
* VP8 / VP9 / AV1: CPU software fallback only (not exposed by current WhateverXe / TGL VA bundles)
* External HDMI output: severe glitching when plugged in, not usable yet
* `MTLCompilerService` sandbox denies on `/Library/GPUBundles/XeCompilerAdapter.bundle` in syslog are harmless

## Modified Source Files & ioreg Verification

Repo: [AbyanDimas/WhateverXe](https://github.com/AbyanDimas/WhateverXe) (base `9092eb4`, 231 unit tests passing in `tools/test.py`).
Modified/added: `WhateverXe/kern_xe.cpp`, `kern_xe.hpp`, `kern_tgl_csb.hpp`, `kern_tgl_context_teardown.hpp`, `kern_display13_sleep_wells.hpp`, `kern_display13_dbuf.hpp`, `kern_display13_power.hpp`, `kern_display13_power_bridge.hpp`, and `tests/`.

Expected `ioreg` properties after boot (`ioreg -l | grep -E "TGL|WEX|EnableMultiContext"`):
* `TGLVDEncReady = Yes`
* `TGLCodechalPitchFixReady = Yes`
* `TGLContextTeardownBarrierReady = Yes`
* `TGLCSB12Routed = Yes`
* `WEXDisplay13SleepWellsReady = Yes`
* `EnableMultiContext = 1`
