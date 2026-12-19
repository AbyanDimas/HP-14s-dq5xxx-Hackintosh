# Graphics, VideoToolbox & Metal (Intel UHD 8086:46b3)

Hardware: Intel UHD Graphics `8086:46b3` (rev `0x0c`, Alder Lake-U 64 EU), eDP `1920x1080` panel scaled `1600x900 @ 60.00Hz` + external HDMI video output, Metal 2, 1536 MB VRAM.
Kext: custom `WhateverXe 0.9.2` (SHA-256 `7f17330284807ed354686eb639eccf5ae00e5126e872b15d6c91dd7964406bc7`) + `XeAV1.kext 1.0.0` + `XeVPx.kext 1.2.0` + `VP9SigningAnchor.kext 1.0.0` + `WhateverXe-Graphics-0.4.6.pkg`.

Framebuffer properties on `PciRoot(0x0)/Pci(0x2,0x0)`:
`framebuffer-patch-enable = 01000000`, `framebuffer-stolenmem = 0000c003`.

Active graphics boot-args:
`-allow3d -disablegfxfirmware -igfxdvmt -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells`

## Patches in WhateverXe 0.9.2 & Userspace Metal Driver

1. **CSB12-intake no-op fix (`kern_xe.cpp`):** Hardware CSB entries can report a non-zero same-context completion (`away == to && !away.idle() && !newQueue && detail == 0 && raw != 0`), which stock validation treated as fatal (`CSB12-intake error=4`). This patch consumes that case cleanly without panicking.
2. **TGLCodechalPitchFix (`kern_xe.cpp`, #235):** `AppleIntelTGLGraphicsVADriver` double-applies `SurfacePitch` in `DW2[20:3]` before `IGAccelVideoContext::patch_codechal_command_buffer` (`0x77a6e`), causing H.264 sharescreen corruption, bitrate overshoot, and `.gpuRestart`. `installTGLCodechalPitchFix` masks `entry[2] &= 0xFFE00007U` beforehand.
3. **TGLContextTeardownBarrier (`kern_tgl_context_teardown.hpp`, #62):** Waits for in-flight post-sync writes before `IGHardwareContext::free` (`0x7C5D8`) and `IGAccelTask::free` (`0x7D4A`) release GPU memory, avoiding WebRTC video teardown `.gpuRestart` loops (Chrome, Meet, Discord).
4. **Display13 S0ix sleep wells (`kern_display13_sleep_wells.hpp`, #299):** Enabled via `-wex-d13-sleep-wells` for clean wake/CSB recovery across Deep Idle (`coolchenK` branch ports).
5. **External HDMI Video Fix — Display13 DBuf/WM/MBUS (#297) & HDMI 8bpc EDID (#268):** Fixes severe external HDMI hotplug glitching/corruption on Alder Lake Display13 (`kern_display13_dbuf.hpp`, `kern_display13_wm.hpp`, `kern_display13_fb_memory.hpp`, `kern_hdmi_edid.hpp`, `kern_display13_power.hpp`), aligning DBuf/watermark/MBUS allocation and clamping HDMI EDID pixel formats cleanly to 8bpc.
6. **Standalone Hardware VP9 & VP8 Decode ([AbyanDimas/XeVPx](https://github.com/AbyanDimas/XeVPx) `v1.2.0`):** Registers `'vp09'` (VP9 Profile 0 8-bit & Profile 2 10-bit via Gen12 HCP VDBOX) and `'vp08'` (VP8 8-bit via Gen12 MFX VDBOX) directly via `VTRegisterVideoDecoderWithInfo` (`XeVPx.bundle` + `XeVPxLdr` chained cleanly on `AppleIntelTGLGraphicsMTLDriver.bundle` alongside `XeAV1Ldr`), keeping `AppleIntelTGLGraphicsVADriver.bundle` pristine Apple-signed and removing the legacy `-wex-vp9` / `desvio.py` / `G15VP9.conf` detour. `VP9SigningAnchor.kext` (`com.hp14s.VP9SigningAnchor`) continues anchoring `HP14S VP9 Software Signing` alongside `b00t0x`.
7. **Native `EnableMultiContext = 1` (`-wex-noccs` removed):** Keeping `-wex-noccs` forced compute shaders (such as `mediaanalysisd` `GPGPU_WALKER`) onto `RCS` (`PRB0`) instead of `CCS`. When entering `darkwakelinger` from a Discord video call followed by a `NotificationCenter` `DisplayWake`, `RCS` hung (`INSTDONE_1 = 0xffdfffff`, `Darkwake Exit Failure`). Removing `-wex-noccs` keeps `EnableMultiContext = 1` and eliminates the sleep/wake blackscreen.
8. **Host-Scheduler & VDBOX Hang Prevention (`kern_tgl_hangfix.hpp`, `v0.9.1` -> enabled on Display13 in `v0.9.2`):**
   * **`Wa_14011060649` (`-wex-noiecp` opt-out):** Sets `VDBOX_CGCTL3F10` (`0x1C3F10`) bit 22 (`IECPUNIT_CLKGATE_DIS`) on `VCS0` under dedicated ForceWake bit 7 to avoid Gen12 VDBOX clock-gating hangs.
   * **`TGLSemKick` (`-wex-nosemkick` opt-out, WEX #239):** Polls `RCS` (`0x2000`) and `BCS` (`0x22000`) for wedged `MI_SEMAPHORE_WAIT` (`RING_WAIT_SEMAPHORE` bit `0x400` stalled at unchanged `ACTHD` >= `1000 ms`) and issues Apple's `clearSemaphoreWait` register write under ForceWake instead of letting `WindowServer` lock up indefinitely.
   * **`TGLScanlineKick` (`-wex-noscanlinekick` opt-out, WEX #320):** Drains `IGHardwareCommandStreamer5::handleSoftwareContextSwitchInterrupt` inline inside `IGScheduler5::checkForProgress` when entered holding the streamer's `IOWorkLoop` gate (`commandQueueStop` deadlock avoidance).
9. **Userspace `AppleIntelTGLGraphicsMTLDriver` Compute/Shader Stability Fixes (`Post-Install/MetalDriver/patch_mtl_compute.sh`, WEX #331):** Applies binding-table prefetch zeroing (`0x39048`: `1f` -> `00` to stop stale descriptor CAT faults / `sig=813`), `Wa_1607854226` 3D-mode `STATE_BASE_ADDRESS` + `PIPE_CONTROL` state cache invalidation (`sba3d` + `sbainval`), faulty Winograd FP16 variant bypass (`0x597fc`), and `MPSIntelOutOfOrderDispatchEnable = 0` in `Info.plist` (serial `PIPE_CONTROL` + DC flush between MPS compute walkers), re-signed alongside `@loader_path/{XeAV1Ldr,XeVPxLdr}`.
10. **Vision / Metal Compiler Compatibility Patches (Sonoma 14.8.9, re-signed with `HP14S VP9 Software Signing`):**
    * **`XeCompilerAdapter.bundle/Contents/MacOS/adapter.dylib` (`_xe_serialized_state` @ `0x1176`, 61B, SHA-256 `efabfeb5e9d06c553dc9d266d2077d1c49f4ccaee2e7a7845159c82554353aeb`):** Allows `ForceVISAPreRAScheduler` (`0x98`), `ForceSimdWidth` (`0x9a`, mask `0xFFC7FFFE`), and `maxTotalThreadsPerThreadgroup` (`0x9c..0x9f <= 1024`) while continuing to reject `0xd5`/`0xd6` and unknown non-zero bytes. Eliminates `1,903 -> 0` Vision/Espresso compute failures (`PersonSeg q=0/1/2`, `HandPose`, `FaceRect`) and enables `PTEffectPersonSegmentationVision` (`512×384 R8Unorm` on Intel Iris Xe).
    * **`AppleIntelTGLGraphicsMTLDriver` (`MPSIntelPlugin_initCNNConvolution_FC` @ `0x3da1b`, 14B, SHA-256 `9487f3ff5013abdb21578807123502186592684110018156e16cb4fb8898de86`):** Sets `kernelInfo.pso = NULL` and returns `1` so MPS falls back cleanly to standard kernels instead of failing AIR validation on `air.media.block.read.ushort8/uint8`. Reduces remaining `PTEffect` Metal source failures `38 -> 0` (`0/859`, `0/859`, `0/857`; `0` `Compiler failed to build request` logs).
    * **Note on native Photo Booth / FaceTime effects:** Apple's native `Portrait`, `Studio Light`, and `Reactions` (`PTEffect`) remain inactive on Intel Sonoma because `AppleDepth.framework/Versions/A/Resources/MLModels/CVM-H{13,14,15}/` ships only precompiled Apple Silicon ANE `.hwx` binaries (no CPU/GPU `.weights`), causing `ADMonocularV2Pipeline` to return `nil` (`PTEffect._delegate = nil`). Separately, `PTVFXRenderEffect` requires `MTLStorageModePrivate` (not `Managed`) for its `8` `16×16` `Depth32Float_Stencil8` textures on Intel Metal.

## Required Workaround (-nodisplaysleepDC6 dc6config=0)

Keep `-nodisplaysleepDC6 dc6config=0` in `boot-args`. Without DMC firmware on Alder Lake, letting display DC6 engage triggers an `EL-null` kernel panic during display power transitions or sleep. `-noDC9` is no longer needed with `-wex-d13-sleep-wells` active.

## Codec Support & Known Issues

* H.264 & HEVC: hardware encode (H.264) and decode (H.264/HEVC) work via pristine `AppleIntelTGLGraphicsVADriver`
* VP9 (`'vp09'`): hardware decode (Profile 0 8-bit & Profile 2 10-bit `P010`) enabled via standalone [AbyanDimas/XeVPx](https://github.com/AbyanDimas/XeVPx) (`XeVPx.kext` + `XeVPx.bundle` + `XeVPxLdr`, `XeVPx-v1.2.0-macOS.pkg`) using Gen12 HCP VDBOX (`IGAccelVideoContextMedia` `0x101`)
* VP8 (`'vp08'`): hardware decode (8-bit `'420v'`) enabled via standalone [AbyanDimas/XeVPx](https://github.com/AbyanDimas/XeVPx) (`v1.2.0`) using Gen12 MFX VDBOX (`IGAccelVideoContextMedia` `0x101`)
* AV1 (`'av01'`): hardware decode enabled via [AbyanDimas/XeAV1](https://github.com/AbyanDimas/XeAV1) (`XeAV1.kext` + `XeAV1.bundle` + `XeAV1Ldr` installed by `XeAV1-v1.0.3-macOS.pkg`) using Gen12 AVP VDBOX (`IGAccelVideoContextMedia` `0x101`)
* External HDMI Video: works cleanly on hotplug without glitching
* External HDMI Audio: currently disabled/reverted to draft (`-wex-hdmi-audio` removed) to preserve internal ALC236 audio stability; see [docs/drafts/hdmi-audio.md](drafts/hdmi-audio.md)
* `MTLCompilerService` sandbox denies on `/Library/GPUBundles/XeCompilerAdapter.bundle` in syslog are harmless

## Expected `ioreg` Verification

Expected `ioreg` properties after boot (`ioreg -lw0 | grep -E "TGL|WEX|EnableMultiContext|XeAV1|XeVPx|LoadedAnchors"`):
* `TGLVDEncReady = Yes`
* `TGLCodechalPitchFixReady = Yes`
* `TGLContextTeardownBarrierReady = Yes`
* `TGLCSB12Routed = Yes`
* `WEXDisplay13SleepWellsReady = Yes`
* `EnableMultiContext = 1`
* `XeAV1Supported = Yes`
* `XeVPxSupported = Yes`
* `TGLWa14011060649Ready = Yes`
* `TGLSemKickReady = Yes`
* `WEXScanlineKickReady = Yes`
* `LoadedAnchors` includes both `"b00t0x"` and `"hp14s-vp9"`
