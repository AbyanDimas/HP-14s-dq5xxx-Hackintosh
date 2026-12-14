# Graphics, VideoToolbox & Metal Architecture (`Intel UHD Graphics 8086:46b3`)

Hardware & driver versions active on HP 14s-dq5xxx:

| Item | Detail |
| :--- | :--- |
| **iGPU** | Intel UHD Graphics (`8086:46b3`, rev `0x0c`, Alder Lake-U 64 EU) |
| **Kext** | Custom `WhateverXe.kext` (`0.8.7`, SHA-256 `2c93253008e8efe37cc4ccd4c9a2f2f3884d8ca269ae86dbf38687519f09f509`) |
| **Userspace / Kexts** | `WhateverXe-Graphics-0.4.6.pkg` (`/Library/Extensions/AppleIntelTGL*`, `/Library/GPUBundles/*`) |
| **Framebuffer Properties** | `PciRoot(0x0)/Pci(0x2,0x0)`: `framebuffer-patch-enable = 01000000`, `framebuffer-stolenmem = 0000c003` |
| **Active `boot-args`** | `-allow3d -disablegfxfirmware -igfxdvmt -nodisplaysleepDC6 -noDC9 dc6config=0 -wex-d13-sleep-wells -wex-noccs` |
| **Panel** | Built-in eDP `1920x1080` (HiDPI / scaled `1600x900 @ 60.00Hz`), `VRAM (Dynamic, Max): 1536 MB`, `Metal 2` |

---

## 1. Custom Patches in `WhateverXe.kext` (`0.8.7`)

Built on upstream `b00t0x/WhateverXe` (`0.8.7`) with the following explicit kernel patches enabled so every stability guarantee is defined and traceable:

### 1.1 `CSB12-intake` Same-Context Completion No-Op (`kern_xe.cpp`)
- **Symptom fixed:** Random kernel panics under multitasking/UI transitions (`CSB12-intake e=0/e=1 error=4`).
- **Root cause:** On Alder Lake (`TGLCSB12Routed`), hardware CSB entries occasionally report a non-zero same-context completion without transitioning queues (`away == to && !away.idle() && !newQueue && detail == 0 && raw != 0`), which stock CSB12 validation treated as an invalid state transition and panicked.
- **Patch:** Consumes `away == to && !away.idle() && !newQueue && detail == 0 && raw != 0` cleanly as a safe no-op without raising `PANIC`.

### 1.2 `TGLCodechalPitchFix` — Sharescreen / H.264 `h264.gva` Fix (`kern_xe.cpp`, upstream `#235`)
- **Symptom fixed:** Severe corruption, bitrate overshoot, flicker, and GPU out-of-bounds read `.gpuRestart` panics during RealTime H.264 hardware encoding (Chrome/Meet/Zoom/Discord sharescreen).
- **Root cause:** `AppleIntelTGLGraphicsVADriver` double-applies `SurfacePitch` bits in `DW2[20:3]` before kernel command buffer patching.
- **Patch:** `installTGLCodechalPitchFix` clears `entry[2] &= 0xFFE00007U` prior to `IGAccelVideoContext::patch_codechal_command_buffer` (`0x77a6e`), restoring accurate pitch calculation.
- **Verification (`ioreg` & VideoToolbox):**
  - `TGLVDEncReady = Yes`
  - `TGLCodechalPitchFixReady = Yes`
  - 1080p RealTime encode (`VTCompressionSessionCreate`, `UsingHW: 1`): `60 frames, 49402 B` (`~823 B/frame`)
  - 4K RealTime encode (`UsingHW: 1`): `30 frames, 47750 B` (`~1591 B/frame`)
  - Hardware decode: `H264_HW_DECODE=1`, `HEVC_HW_DECODE=1`

### 1.3 `TGLContextTeardownBarrier` — WebRTC Context Teardown Barrier (`kern_tgl_context_teardown.hpp`, upstream `#62`)
- **Symptom fixed:** Desktop freeze / `.gpuRestart` storms when closing or toggling WebRTC video/sharescreen streams (Chrome, Google Meet, Discord, WhatsApp).
- **Root cause:** Context/task free paths deallocated backing resources before in-flight GPU post-sync writes drained.
- **Patch:** Installs a teardown drain barrier ahead of `IGHardwareContext::free()` (`__ZN17IGHardwareContext4freeEv`, `0x7C5D8`) and `IGAccelTask::free()` (`__ZN11IGAccelTask4freeEv`, `0x7D4A`).
- **Verification:** `TGLContextTeardownBarrierReady = Yes` in `ioreg`; `10x` consecutive create + 1080p RealTime encode + teardown loop completed with `0` crashes or `.gpuRestart`.

### 1.4 `WEXDisplay13SleepWellsReady` — Display13 S0ix Sleep Wells & DBUF (`-wex-d13-sleep-wells`, upstream `#299`)
- **Symptom fixed:** Sleep/wake instability and CSB wake desync on Alder Lake Display13 (`coolchenK` `fix/tgl-csb-s0ix-wake` + `fix/display13-s0ix-sleep-wells-and-dbuf`).
- **Verification:** `WEXDisplay13SleepWellsReady = Yes`, `WEXDisplay13HostPowerReady = Yes`, `WEXDisplay13ShutdownReady = Yes`.

### 1.5 `-wex-noccs` (`WhateverXeNoCCS`, upstream `#163` / `#267`)
- **Symptom fixed:** Desktop freeze where mouse cursor still moves while UI/WindowServer hangs (`Hung/Stuck ring: CCS sig 1000` followed by `.gpuRestart` loops under multitasking).
- **Root cause:** `AppleIntelTGLGraphics` sets `EnableMultiContext = 1`, dispatching Metal Compute to `CCS` (`eng 2`) concurrently with `RCS` (`eng 0`). Per Intel Gen12 PRM Vol. 14 (*"SVSM: Dual Context - Invalidate hang"*), concurrent RCS + CCS execution triggers a hardware invalidate hang on Gen12 LP.
- **Patch:** With boot-arg `-wex-noccs`, `WhateverXe` patches `EnableMultiContext` -> `EnableMultiContexX` in `AppleIntelTGLGraphics` (`0x94AC6`), forcing Metal Compute onto `RCS` so `CCS` stays unused (`consumed=0`).
- **Verification:**
  - `WhateverXeNoCCS = <01000000 01000000>` in `ioreg`
  - Concurrent `2000x` Metal Render + Compute stress test passed (`RCS` `eng 0` `err=0`, `retries=0`, `fallback=0`)

---

## 2. Mandatory Display Power Workaround (`-nodisplaysleepDC6 -noDC9 dc6config=0`)

Do **not** remove `-nodisplaysleepDC6 -noDC9 dc6config=0` while running Alder Lake without signed/compatible DMC firmware. Removing these flags triggers an `EL-null` kernel panic during display power transitions / sleep. See [sleep-power-thermal.md](sleep-power-thermal.md) for trade-offs.

---

## 3. Video Codecs & Known Issues

| Codec | Hardware Acceleration | Status / Notes |
| :--- | :--- | :--- |
| **H.264** | Yes (`AppleIntelTGLGraphicsVADriver`) | Encode (`HW=1`) & Decode (`H264_HW_DECODE=1`) verified |
| **HEVC (H.265)** | Yes | Hardware Decode (`HEVC_HW_DECODE=1`) verified |
| **VP8 / VP9 / AV1** | No (CPU fallback) | Not exposed by current `WhateverXe` / TGL VA bundle; Chrome/Discord decode in software |

- **External HDMI Output:** Plugging an external monitor via HDMI currently causes severe display glitching and is **not usable** at this time.
- **Sandbox log noise (harmless):** `MTLCompilerService` sandbox deny messages referencing `/Library/GPUBundles/XeCompilerAdapter.bundle` are benign in macOS syslog.
