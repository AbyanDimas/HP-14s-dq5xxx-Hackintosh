# Graphics, VideoToolbox, DRM and Metal (Intel UHD 8086:46b3)

Hardware: Intel UHD Graphics 8086:46b3 (rev 0x0c, Alder Lake-U 64 EU), internal AUO eDP 1920x1080 panel scaled 1600x900 @ 60.00 Hz + external HDMI video output, Metal 2, 1536 MB VRAM.

Current production stack on v4.4.0 (macOS Sonoma 14.8.9 / 23J631):
- [WhateverXe 0.9.2-hp14s.2](https://github.com/AbyanDimas/WhateverXe/releases/tag/v0.9.2-hp14s.2) (SHA-256 388f3c633e714e8c4bf72389187e10aef1538f8bf58a40ae0ee61e98d600ddc1)
- AppleIntelTGLCompat 0.8.1 (bundled with WhateverXe)
- [XeDRMFix 1.1.2](https://github.com/AbyanDimas/XeDRMFix/releases/tag/v1.1.2) (PageGuard 1.1.2-apfs1, SHA-256 1a3b806f468f1109b487a8b140d3dad5a40fcf48b2eaea6c0ac00bddc54a7a85)
- [XeAV1 1.0.5](https://github.com/AbyanDimas/XeAV1/releases/tag/v1.0.5) (SHA-256 b295135cecebbcffb175e2e24576d0997c6951ec656185a0a24d72e2bae2f4b5)
- [XeVPx 1.2.2](https://github.com/AbyanDimas/XeVPx/releases/tag/v1.2.2) (SHA-256 683c1d5e8bb47febbbe89c9fff521b1c2aaed347bca256e8720629dd571265a9)
- VP9SigningAnchor 1.0.0 (trusts HP14S VP9 Software Signing alongside b00t0x via AMFIAnchor 0.1.2)
- Userspace payload: WhateverXe-Graphics-0.4.6.pkg in /Library/Extensions and /Library/GPUBundles. On 2026-12-25, /Library/GPUBundles/XeAV1.bundle and XeVPx.bundle were upgraded from 1.0.0 to signed rebuilds carrying the main-branch fixes (128-byte pitch align, IOObjectRelease lifetime fix, AV1 shift UB fix, VP8 KfYModeProb/KfUVModeProb fix; backup in ~/Desktop/gpu_bundles_backup_20261225/). On 2026-12-29, AppleIntelTGLGraphicsVADriver.bundle received VALeakFix (see below; backup in /Library/VALeakFix-backup/).

Framebuffer properties on PciRoot(0x0)/Pci(0x2,0x0):
framebuffer-patch-enable = 01000000, framebuffer-stolenmem = 0000c003.

Active graphics boot-args:
-allow3d -disablegfxfirmware -igfxdvmt -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells -wex-d13-dither

Note: keep -nodisplaysleepDC6 dc6config=0. Without DMC handling on Alder Lake DC6 transitions, enabling DC6 causes EL-null kernel panics during display power changes or sleep. -noDC9 and -wex-noccs are not needed with -wex-d13-sleep-wells active (removing -wex-noccs keeps EnableMultiContext = 1 and prevents RCS darkwake exit hangs).

## WhateverXe 0.9.2-hp14s.2 patches

1. CSB12-intake no-op fix (kern_xe.cpp): consumes non-zero same-context CSB completion entries without panicking.
2. TGLCodechalPitchFix (#235): masks entry[2] &= 0xFFE00007U before patch_codechal_command_buffer to fix H.264 sharescreen corruption and .gpuRestart.
3. TGLContextTeardownBarrier (#62): waits for post-sync writes before context/task free to prevent WebRTC teardown restart loops.
4. Display13 S0ix sleep wells (#299, -wex-d13-sleep-wells): clean wake and CSB recovery across Deep Idle.
5. External HDMI DBuf/WM/MBUS (#297) and 8bpc EDID (#268): glitch-free HDMI video hotplug.
6. TGLHangFix (kern_tgl_hangfix.hpp): Wa_14011060649 (IECPUNIT clock-gate disable under ForceWake bit 7, opt-out -wex-noiecp), TGLSemKick (clears wedged MI_SEMAPHORE_WAIT on RCS/BCS, opt-out -wex-nosemkick), and TGLScanlineKick (opt-out -wex-noscanlinekick). Updated in hp14s.2 to use atomic telemetry counters, safe forcewake release when GPU enters D3, and sleep-transition abort inside wrapCheckForProgress.
7. Display13 spatial dither (kern_display13_dither.hpp, -wex-d13-dither): read-only telemetry by default; sets PIPE_MISC_A bit 0x10 (type 00b) on active Combo DDI A/B 6 bpc eDP panel. Verified live as curPipeMisc=0x1800050 (bit 0x10 = 1).
8. Display13 BLSmoother: 125 Hz quadratic ease-out backlight ramp (snap on boot/wake/zero, opt-out -wex-no-bls).
9. Userspace MetalDriver fixes (Post-Install/MetalDriver/patch_mtl_compute.sh, XeCompilerAdapter adapter.dylib, MPSIntelPlugin_initCNNConvolution_FC): eliminates CAT faults (sig=813), 1,903 -> 0 Vision/Espresso failures, and 38 -> 0 PTEffect Metal failures. Native Photo Booth / FaceTime effects remain inactive on Intel Sonoma because AppleDepth ships ANE-only .hwx models (no CPU/GPU weights).

## XeDRMFix 1.1.2 (APFS PageGuard)

Root cause of the 2026-12-24 00:57 WindowServer SIGBUS crash during logout:
- dyld_shared_cache_x86_64h (SkyLight 0x5ca4adf: 0x74 -> 0xEB) and .02 (AppleGVA 0x36179a: ke1 -> keX) both carry UF_COMPRESSED (0x80020).
- On chunk [0x5ca4000, 0x5ca8000) (16 KiB), hashing with live byte 0xEB produced 18fe4a922f7086706ac4068ae8404d8f33af97b5f635c06c849e2af805b01b32 (matching the APFS mismatch log); restoring 0x74 produced 6511a40c1fc7c5707eeabb158fa555c4372465acd55a002f5a5cc17153c6b2b5 (matching expected hash).
- Fix: PageGuard 1.1.2-apfs1 pre-evicts tracked neighbour pages in _vnode_pagein (64 KiB window, per-thread ActiveThreadSet anti-recursion) and restores original bytes before _cs_validate_page / _cs_validate_range revalidation. Escape hatches: -xedrmfixoff, -xedrmnoevict, -xedrmnorevalidate.
- Offsets are pinned specifically to Sonoma 14.8.9 (23J631).

50-cycle live refault stress test (SkyLight 30 cycles + AppleGVA .02 20 cycles):
```text
XeDRMFixEvictions: 2 -> 52  XeDRMFixEvictionErrors=0  XeDRMFixRevalidationFailures=0
SkyLight 0x5ca4adf = 0xeb (intact)  AppleGVA .02 0x36179a = 0x58 (intact)
XeDRMFixKE1Hits: 1 -> 22  XeDRMFixWSYUVHits: 1 -> 31
WindowServer PID 165 intact; 0 hash_mismatch; 0 decmpfs error 94; 0 SIGBUS
```

## XeAV1 1.0.5 and XeVPx 1.2.2

- XeAV1 1.0.5: registers 'av01' on Gen12 AVP VDBOX (IGAccelVideoContextMedia 0x101). Adds AV1 color/HDR10 (CLL/MDCV conversion to CTA-861.3 / CoreVideo), chroma location, and CleanAperture propagation; resets stale HDR state on resetDpb() and HDR-to-SDR transitions; adds OutputPoolRequestedMinimumBufferCount ([0, 64]); adds bounds/null guards and one-shot HW recovery after sleep/wake.
- XeVPx 1.2.2: registers 'vp09' (Gen12 HCP) and 'vp08' (Gen12 MFX). Adds cached fallback CVPixelBufferPool (avoids per-frame IOSurface churn on YouTube resolution/10-bit switches), vpcC v1 CICP color parsing, VP8 BT.601 color tags, OutputPoolRequestedMinimumBufferCount ([0, 64]), bounds/null guards, one-shot HW recovery, and atomic VideoToolbox loader filtering.
- Minor cosmetic note: ioreg VersionInfo strings on XeAV1/XeVPx still show compile-time REL-101/REL-120; kextstat reports the actual bundle versions 1.0.5 and 1.2.2.

## Deep GPU, Metal, OpenGL and VideoToolbox stress test (2026-12-24 13:02-13:06)

```text
Metal 2 2-queue compute (4M x 64 rounds x 20 iters): 249.5 ms, statusErr=0, cpuBad=0, diffAB=0
Metal 2 4K 3840x2160 RGBA8 ping-pong x60:            233.7 ms, statusErr=0, alphaBad=0, nonzero=8294400
IOSurface 1080p/4K churn x120:                        66.2 ms, fail=0
OpenGL 4.1 Core 60x 1080p FBO + 4-quadrant readback: 252.8 ms, bad=0, glErr=0x0
H264_1080p_3x (180/180):    encHW=1 decHW=1 decErr=0 pixBad=0 mtlErr=0 DEC 9.35/18.04ms
H264_4K_2x (60/60):         encHW=1 decHW=1 decErr=0 pixBad=0 mtlErr=0 DEC 27.76/46.07ms
HEVC_1080p_2x (120/120):    decHW=1         decErr=0 pixBad=0 mtlErr=0 DEC 11.66/20.92ms
HEVC_4K_2x (60/60):         decHW=1         decErr=0 pixBad=0 mtlErr=0 DEC 32.40/56.73ms
H264_1080p+MTL_CONC (90/90):encHW=1 decHW=1 decErr=0 pixBad=0 mtlErr=0 DEC 10.91/16.64ms
AV1 test_vt_av1: Case1-KF/PF/ShowExisting, Case2-2x2Tile, Case3-10bit (0x8000) -> 100% bit-exact
AV1 test_4k_100: 1088-2x2, ABR-4K-2x2, ABR-4K-4x2 8-tile, 4K-2176-FG, 4K-2176-10b -> 100.00% bit-exact
VP9/VP8 test_vt_vpx: vp09 & vp08 VTIsHardwareDecodeSupported=1, UsingHardwareAcceleratedVideoDecoder=1
Post-stress: IntelAccelerator recoveryCount=0, gartUsedBytes=127 MB / 7.51 GB, 0 GPU Hang/Restart
```

Honest gap: cold CLI callers that invoke VideoToolbox before Metal loads return -12906 on XeAV1 attempt 0 and on XeVPx until MTLDriver loads XeVPxLdr (GUI apps load Metal first).

## 2026-12-25 XeAV1/XeVPx bundle fixes

- XeVPx.bundle (SHA-256 4b64f51fb3da71337d9e4d7a2d581c635ebc44f788fcd9a19cb0989cd078ee3f): RFC 6386 KfYModeProb/KfUVModeProb on VP8 keyframes, 128-byte pitch alignment, deferred IOObjectRelease(svc). Verified via VideoToolbox: test-25fps.vp8.pack 250/250 (bad=0, down from 250/250 corrupt), vp9.pack 250/250, vp9_2.pack 250/250 (repro_new_vpx), and bear-*.webm.
- XeAV1.bundle (SHA-256 5cdf1dd4bc49004aa85652f043a71d0effb59f36613cbdc089d9a77c7ab12cfc): signed left-shift UB fix in av1_parser.cpp, 128-byte pitch alignment, deferred IOObjectRelease(svc). Compared vs dav1d 1.6.0: bbb_1080p_av1.mp4 0/5 diff, av1-1-b8-02-allintra.ivf 0/39 diff (and 39/39 via VideoToolbox), av1-svc-L2T2.ivf 0/16 diff. Minor remaining luma-only edge deltas when lf != 0 (U/V bit-exact).

## 2026-12-29 AppleIntelTGLGraphicsVADriver leak fix (VALeakFix)

Full writeup and source live in [docs/drafts/vadriver-leak-fix.md](drafts/vadriver-leak-fix.md) and [docs/drafts/VALeakFix.c](drafts/VALeakFix.c).
- Root cause of Finder/Preview stalls, stalling for detach from IntelAccelerator (15 s), 0xE00002C7, and WindowServer timed out fence: 5 leaks inside AppleIntelTGLGraphicsVADriver 16.0.32 drove a single VTDecoderXPCService to 826 IGAccelSharedUserClient instances (pushing IntelAccelerator to 1,016 children against kIOServiceBusyMax = 1024).
- Patched 4 wrapper destructors (H264, MPEG4VC1, MPEG2, cap20) missing m_decoder deletion and HEVC surface dec+0x5250 leaked when dec+0xbae == 0.
- Installed under /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle (loaded via LC_LOAD_DYLIB @loader_path/VALeakFix in Contents/MacOS/P, TGLVA untouched and byte-identical, ad-hoc signed, backup at /Library/VALeakFix-backup/). Runtime flags: VALEAKFIX_DISABLE=1, VALEAKFIX_LOG=1.
- Verified: system IGAccelSharedUserClient dropped 170 -> 41, zero per-session leaks across 32 vt_mega cases + 50/50 H.264/HEVC leak checks + QuickLook/Preview/Metal/MPS/OpenGL/Vision, zero stalls, zero 0xE00002C7, zero fence timeouts, recoveryCount = 0.
- Note: WindowServer transaction timed out events appear independently of GPU stalls (e.g. during WhatsApp window visibility transitions), and Firefox GPU Helper sandbox lookups + task_info(flavor=22) SDK 27 warnings are normal macOS behavior.

## Expected ioreg checks after boot

- TGLHangFixGate = Yes
- WEXDisplay13DitherEnabled = Yes, WEXDisplay13DitherLive shows curPipeMisc 0x1800050 (bit 0x10 = 1)
- XeDRMFixVersion = 1.1.2, XeDRMFixPageGuardActive = Yes, XeDRMFixEvictionErrors = 0, XeDRMFixRevalidationFailures = 0
- XeAV1Supported = Yes, XeVPxSupported = Yes
- LoadedAnchors includes both b00t0x and hp14s-vp9
- WindowServer stays stable across logout/sleep/memory pressure with zero hash_mismatch or decmpfs error 94
