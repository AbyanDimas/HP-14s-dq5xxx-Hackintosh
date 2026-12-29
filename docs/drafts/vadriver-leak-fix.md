# Draft: AppleIntelTGLGraphicsVADriver Leak Fix (VALeakFix) and GPU/Compositor Audit

Date: 2026-12-29
Target: HP Laptop 14s-dq5xxx (Intel Core i3-1215U, Intel UHD 8086:46b3 rev 0x0c, macOS Sonoma 14.8.9 / 23J631)
Scope: userspace /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle only (EFI disk0s1 untouched, Mounted: No, no reboot).
Source companion: docs/drafts/VALeakFix.c
Status: installed and verified on target; committed in dev branch for reference.

## 1. Symptoms and root-cause cascade

Observed issues before patching:
- Finder and Preview stalls with deferral block timed out after 500ms.
- Preview hang stacks in IOGraphicsAccelerator2::newUserClient -> IOService::attach -> thread_block_reason.
- Repeated 15 s kernel stalls: stalling for detach from IntelAccelerator.
- IOAccelerator failures: Failed to create an IOAccelDevice... IOServiceOpen returned kIOReturn(0xE00002C7).
- WindowServer timed out fence and VTDecoderXPCService Flow_QT0::physicalAcceleratorDispose (m_physical_accel_created == false).

Proven root cause:
1. A single VTDecoderXPCService process accumulated 826 IGAccelSharedUserClient instances (pushing IntelAccelerator to 1,016 children against XNU kIOServiceBusyMax = 1024), 824 x 588 KB MALLOC_LARGE allocations, and 2,476 x 8 KB + 1,647 x 4 KB IOAccelerator mappings.
2. Because IOAccelResourceCreate retains IOAccelShared, any unreleased IOAccelResource keeps the IGAccelSharedUserClient alive even after IOAccelDevice and VideoContext are released.
3. AppleIntelTGLGraphicsVADriver 16.0.32 (LC_UUID 00204000-0263-4092-B483-CC2544D26350, stock SHA-256 c7bdb82ebca8796d0cb92672858651b2534146a8d44349c6faa3643446483d00) had 5 distinct leak bugs described below.

## 2. Exact bugs patched by VALeakFix

VALeakFix avoids binary trampolines inside AppleIntelTGLGraphicsVADriver and instead replaces __DATA_CONST vtable entries [0] and [1] after verifying LC_UUID, exact helper/function prologues, exact instruction bytes, and original vtable targets. Pages are switched RW -> RO via vm_protect (with VM_PROT_COPY fallback).

### Bugs 1-4: Missing m_decoder deletion in 4 wrapper destructors

Cross-referencing all callers of decoder factory 0x218c90 yields exactly 5 wrapper classes: 0x227fa5 (H264), 0x22ab67 (HEVC), 0x22f571 (MPEG4VC1), 0x2315dc (MPEG2), and 0x23bf27 (cap20). Only HEVC (0x22a760) calls vtable[7]() and helper 0x228290(&m_decoder) before zeroing the pointer. The other 4 zero the slot without deleting m_decoder:

| Wrapper | Caps | Vtable VM | Orig [0] / [1] | Dtor VM | Zero insn VM | Slot offset |
|---|---|---:|---|---:|---:|---:|
| H264 | cap[16,24] (0x1/0x200) | 0x75cd98 | 0x227d10 / 0x227d30 | 0x227b90 | 0x227c09 | +0x3a8 |
| MPEG4VC1 | cap[18,19] (0x1/0x20, 0x1/0x40) | 0x75cef8 | 0x22f290 / 0x22f2b0 | 0x22f170 | 0x22f1e9 | +0x160 |
| MPEG2 | cap[17] (0x1/0x2) | 0x75cf88 | 0x2312d0 / 0x2312f0 | 0x2311c0 | 0x231239 | +0x160 |
| cap20 | cap[20] (0x1/0x400) | 0x75d0a8 | 0x23bc00 / 0x23bc20 | 0x23bac0 | 0x23bb39 | +0x1f8 |

Fix: each wrapper [0] and [1] calls cleanup_slot() before chaining to the original thunk:
- If *slot is non-null, call the vtable slot 7 callback on *slot if non-null, call helper 0x228290(slot), and zero *slot.
- All 4 destructors are only called through their own [0] thunk (and [1] calls [0] directly then operator delete), so no direct callers bypass the vtable patch.
- Helper 0x228290 prologue guard: 55 48 89 e5 48 83 ec 10 48 89 7d f8 48 8b 45 f8 48 83 38 00.
- Observed sub-object callbacks during test: H264 vt7=0x0f3c50 / vt1=0x135d40; MPEG2 and MPEG4VC1 vt7=0x0f3c50 / vt1=0x144450.

### Bug 5: HEVC m_surface_5250 leaked when flag 0xbae == 0

Traced via temporary IOAccelResourceCreate/Release GOT hook inside VTDecoderXPCService during HEVC 1-frame decode (leaving 1 live IOAccelResource per session after HEVC_vt1_after):
- Allocation backtrace: VA+0x631ae -> VA+0x63873 -> VA+0x40e03 -> VA+0x137c28 -> VA+0x139eea -> VA+0x8d242 -> VA+0x22d0f1 -> VA+0x22d206 -> VA+0x15ab2.
- At 0x137c23 (inside 0x137620), HEVC allocates surface dec+0x5250 (size 0x1a0) via 0x40d00 and sets dec+0x53b8 = 1 at 0x137c49..0x137c56 without checking dec+0xbae.
- In FreeResources 0x772f0 at 0x7759d..0x775c3, freeing dec+0x5250 via FreeSurface 0x40f20 is gated by testb $0x1, 0xbae(%rax). Whenever dec+0xbae == 0, dec+0x5250 is never freed.

Fix: wrap HEVC vtable 0x75ce68 ([0]=0x22a8c0, [1]=0x22a8e0). Before chaining to the original dtor:
- Verify dec (self+0x2e8) has vtable 0x758400 (HEVC G12) or 0x755bf0 (HEVC base).
- If (dec[0x53b8] & 1) && !(dec[0xbae] & 1) and dec+0x10 (osInterface) is non-null, call FreeSurface 0x40f20(osInterface, dec+0x5250, NULL) and clear dec[0x53b8] = 0.
- If dec[0xbae] & 1 is set, Apple's own 0x775c3 path handles freeing.
- Extra guards checked before patching HEVC: 0x40f20 prologue (20 bytes), 0x7759d bad check (11 bytes), and 0x137c49 flag store (14 bytes).

## 3. Binary integration, signing, backup, and rollback

Build command:
```sh
clang -arch x86_64 -dynamiclib -O2 -Wall -Wextra -Werror \
  -install_name @loader_path/VALeakFix \
  -o VALeakFix.dylib docs/drafts/VALeakFix.c
```

Installation changes under /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle:
- Live original bundle backed up to /Library/VALeakFix-backup/AppleIntelTGLGraphicsVADriver.bundle.
- Added Contents/MacOS/VALeakFix (root:wheel, 0755, 36,336 bytes after signing).
- Inserted LC_LOAD_DYLIB @loader_path/VALeakFix (exact 48 bytes) into Contents/MacOS/P zero pad (ncmds 22->23, sizeofcmds 2976->3024, 69,424 bytes after signing).
- TGLVA (154,528 bytes, SHA-256 adb3abf197f2dbb13b1d7ae3a3702a001729805e5b3e7cec8d7894e786b9146c) verified byte-identical to backup. TGLVA links @loader_path/P, so VALeakFix loads automatically in every process that loads AppleIntelTGLGraphicsVADriver.
- VADriver __DATA[0x761f00:+0xbb0] SHA-256 verified unchanged at 46c41b336f3823338296fb547564cedda1cb9c784ae2b79ff2d200c364ffa45c (TGLVA integrity check at 0x1cdf6).
- Signed ad-hoc (codesign -f -s -) on VALeakFix, P, and top-level bundle because neither OCLP Hackintosh Mod nor HP14S VP9 private signing keys are present on host or target. Verified codesign --verify -vv reports valid on disk and satisfies its Designated Requirement.
- Both VTDecoderXPCService and VTEncoderXPCService carry com.apple.security.cs.disable-library-validation. QuickLookUIService, mediaanalysisd, and openAndSavePanelService have flags=0x0. Preview.app maps MTLDriver/GLDriver only (not VADriver).
- Runtime env flags: VALEAKFIX_DISABLE=1 disables patching; VALEAKFIX_LOG=1 logs patch/cleanup events to stderr.

Rollback command:
```sh
sudo rm -rf /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle && \
sudo cp -Rp /Library/VALeakFix-backup/AppleIntelTGLGraphicsVADriver.bundle \
  /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle && \
sudo killall VTDecoderXPCService
```

## 4. Verification results (2026-12-29)

### Before vs after Bug 5 (HEVC_1f)

After installing Bugs 1-4 only (before Bug 5):
```text
H264_0f_x20   sess=20 frames=0 hw=1 cerr=0 derr=0 okf=0   sys_uc: 45->45 (d=+0)  vt_uc: 3->3 (d=+0)
H264_1f_x20   sess=20 frames=1 hw=1 cerr=0 derr=0 okf=20  sys_uc: 45->45 (d=+0)  vt_uc: 3->3 (d=+0)
HEVC_0f_x20   sess=20 frames=0 hw=1 cerr=0 derr=0 okf=0   sys_uc: 45->45 (d=+0)  vt_uc: 3->3 (d=+0)
HEVC_1f_x20   sess=20 frames=1 hw=1 cerr=0 derr=0 okf=20  sys_uc: 45->65 (d=+20) vt_uc: 3->23 (d=+20)
```

After installing Bugs 1-5 and restarting VTDecoderXPCService (system IGAccelSharedUserClient dropped 170 -> 41):
```text
H264_warm         sess= 1 f=1 hw=1 cerr=0 derr=0 okf= 1  sys_uc:43->44(+1)  vt_uc:0->2(+2)
HEVC_warm         sess= 1 f=1 hw=1 cerr=0 derr=0 okf= 1  sys_uc:44->44(+0)  vt_uc:2->2(+0)
H264_360_1f_x50   sess=50 f=1 hw=1 cerr=0 derr=0 okf=50  sys_uc:44->44(+0)  vt_uc:2->2(+0)
H264_1080_3f_x20  sess=20 f=3 hw=1 cerr=0 derr=0 okf=60  sys_uc:44->44(+0)  vt_uc:2->2(+0)
HEVC_360_1f_x50   sess=50 f=1 hw=1 cerr=0 derr=0 okf=50  sys_uc:44->44(+0)  vt_uc:2->2(+0)
HEVC_1080_3f_x20  sess=20 f=3 hw=1 cerr=0 derr=0 okf=60  sys_uc:44->44(+0)  vt_uc:2->2(+0)
HEVC_10b_1f_x20   sess=20 f=1 hw=1 cerr=0 derr=0 okf=20  sys_uc:44->44(+0)  vt_uc:2->2(+0)
H264_HW_ENC_x20   sess=20 ok=20                          sys_uc:44->44(+0)
```

### Live VTDecoderXPCService memory & leaks stability

vmmap -summary across 2+2 -> 50+50 -> 100+100 (H264 + HEVC):
```text
after_warmup_2+2:  uc=2  IOAccelerator=552K (5)  MALLOC_LARGE=64K (1)  MALLOC_LARGE (empty)=8952K (12)
after_50+50:       uc=2  IOAccelerator=552K (5)  MALLOC_LARGE=64K (1)  MALLOC_LARGE (empty)=9044K (13)
after_100+100:     uc=2  IOAccelerator=552K (5)  MALLOC_LARGE=64K (1)  MALLOC_LARGE (empty)=9044K (13)
```

leaks -groupByType (separate processes):
```text
H264_after_1:   1 leak for 272 total leaked bytes (malloc<272>)
H264_after_51:  1 leak for 272 total leaked bytes (malloc<272>)
HEVC_after_1:   1 leak for 272 total leaked bytes (malloc<272>)
HEVC_after_51:  1 leak for 272 total leaked bytes (malloc<272>)
```
Zero bytes leaked per session across 50 H.264 and 50 HEVC sessions (the single 272-byte block is a one-time init allocation).

### Mega VideoToolbox suite (vt_mega, all 32 cases)

```text
WARM_H264                  s= 1 gf=15 hw=1 ce= 0 de= 0 ok= 15 sys:44->45(+1) vt:0->2(+2)
WARM_HEVC                  s= 1 gf=15 hw=1 ce= 0 de= 0 ok= 15 sys:45->45(+0) vt:2->2(+0)
H264_128_x20               s=20 gf= 1 hw=1 ce= 0 de= 0 ok= 20 sys:45->45(+0) vt:2->2(+0)
H264_360_B15_x20           s=20 gf=15 hw=1 ce= 0 de= 0 ok=300 sys:45->45(+0) vt:2->2(+0)
H264_720_B5_x20            s=20 gf= 5 hw=1 ce= 0 de= 0 ok=100 sys:45->44(-1) vt:2->2(+0)
H264_1080_B5_x20           s=20 gf= 5 hw=1 ce= 0 de= 0 ok=100 sys:44->44(+0) vt:2->2(+0)
H264_4K_B3_x15             s=15 gf= 3 hw=1 ce= 0 de= 0 ok= 45 sys:44->44(+0) vt:2->2(+0)
HEVC_128_x20               s=20 gf= 1 hw=1 ce= 0 de= 0 ok= 20 sys:44->44(+0) vt:2->2(+0)
HEVC_360_B15_x20           s=20 gf=15 hw=1 ce= 0 de= 0 ok=300 sys:44->44(+0) vt:2->2(+0)
HEVC_720_B5_x20            s=20 gf= 5 hw=1 ce= 0 de= 0 ok=100 sys:44->44(+0) vt:2->2(+0)
HEVC_1080_B5_x20           s=20 gf= 5 hw=1 ce= 0 de= 0 ok=100 sys:44->44(+0) vt:2->2(+0)
HEVC_4K_B3_x15             s=15 gf= 3 hw=1 ce= 0 de= 0 ok= 45 sys:44->44(+0) vt:2->2(+0)
HEVC_10b_360_x20           s=20 gf= 5 hw=1 ce= 0 de= 0 ok=100 sys:44->44(+0) vt:2->2(+0)
HEVC_10b_1080_x15          s=15 gf= 3 hw=1 ce= 0 de= 0 ok= 45 sys:44->44(+0) vt:2->2(+0)
HEVC_10b_4K_x10            s=10 gf= 2 hw=1 ce= 0 de= 0 ok= 20 sys:44->44(+0) vt:2->2(+0)
H264_ABORT_x40             s=40 gf=15 hw=1 ce= 0 de= 0 ok=600 sys:44->44(+0) vt:2->2(+0)
HEVC_ABORT_x40             s=40 gf=15 hw=1 ce= 0 de= 0 ok=600 sys:44->44(+0) vt:2->2(+0)
HEVC_4K_ABORT_x20          s=20 gf= 3 hw=1 ce= 0 de= 0 ok= 60 sys:44->44(+0) vt:2->2(+0)
H264_RESSWITCH_x10         r=10 ce= 0 de= 0 ok=430 sys:44->44(+0) vt:2->2(+0)
HEVC_RESSWITCH_x10         r=10 ce= 0 de= 0 ok=430 sys:44->45(+1) vt:2->2(+0)
HEVC10_RESSWITCH_x8        r= 8 ce= 0 de= 0 ok=120 sys:45->45(+0) vt:2->2(+0)
H264_CORRUPT_x20           s=20 gf= 1 hw=1 ce= 0 de= 0 ok=  0 sys:45->45(+0) vt:2->2(+0)
HEVC_CORRUPT_x20           s=20 gf= 1 hw=1 ce= 0 de= 0 ok=  0 sys:45->45(+0) vt:2->2(+0)
CONCURRENT_8T_x160         8thr ok=160 err= 0 sys:45->45(+0) vt:2->2(+0)
ENC_H264_1080_x20          s=20 ok=20 err= 0 sys:45->45(+0) vt:2->2(+0)
ENC_H264_ABRUPT_x20        s=20 ok=20 err= 0 sys:45->45(+0) vt:2->2(+0)
ENC_HEVC_1080_x20          s=20 ok=20 err= 0 sys:45->45(+0) vt:2->2(+0)
ENC_HEVC_10b_x15           s=15 ok=15 err= 0 sys:45->45(+0) vt:2->2(+0)
ENC_HEVC_ABRUPT_x20        s=20 ok=20 err= 0 sys:45->45(+0) vt:2->2(+0)
XFER_420v_BGRA_1080_x30    n=30 err= 0 sys:45->45(+0) vt:2->2(+0)
XFER_x420_BGRA_4K_x15      n=15 err= 0 sys:45->45(+0) vt:2->2(+0)
XFER_BGRA_420v_1080_x30    n=30 err= 0 sys:45->45(+0) vt:2->2(+0)
```

### Direct VADriver, AVFoundation, AV1/VPx, Metal, MPS, OpenGL, Vision, QuickLook, Preview

```text
Direct VADriver cap[16,17,18,19,24] x20 (640p/4K alternating): errs=0, leaked_uc=0, 0 leaks for 0 total leaked bytes
AVAssetReader + AVAssetImageGenerator H264_MP4_x20 (1080p): rd_ok=20 th_ok=20 sys_uc:44->44(+0)
AVAssetReader + AVAssetImageGenerator HEVC_MP4_x20 (1080p): rd_ok=20 th_ok=20 sys_uc:44->44(+0)
qlmanage -t MP4 thumbnails: test_h264.mp4.png (3.9 KB), test_hevc.mp4.png (3.5 KB)
AV1_64_8b_x30 (XeAV1.bundle):    s=30 f=2 hw=1 ce=0 de=0 ok=60 sys:42->42(+0) vt:0->0(+0)
AV1_128_2x2_x30 (XeAV1.bundle):  s=30 f=2 hw=1 ce=0 de=0 ok=60 sys:42->42(+0) vt:0->0(+0)
AV1_64_10b_x20 (XeAV1.bundle):   s=20 f=2 hw=1 ce=0 de=0 ok=40 sys:42->42(+0) vt:0->0(+0)
VP9_p0_0f_x30 (XeVPx.bundle):    s=30 f=0 hw=1 ce=0 de=0 ok= 0 sys:42->42(+0) vt:0->0(+0)
VP8_320_x30 (XeVPx.bundle):      s=30 f=1 hw=1 ce=0 de=0 ok=30 sys:42->42(+0) vt:0->0(+0)
MTL compile30+compute30:         sys_uc 45->44(-1) (0 compile errs, 0 command buffer failures)
MTL 1080p IOSurface Render x60:  ok=60 sys_uc 46->46(+0)
CoreImage blur 720p x40:         sys_uc 44->44(+0)
OpenGL CGL 3.2 FBO x40:          err=0 sys_uc 44->44(+0)
MPS blur30=30 matmul20=20:       sys_uc 42->42(+0) (using MTLCopyAllDevices)
Vision OCR x15 / warm x5 / acc x25: err=0, +2 transient then +0 then -4 (46->42)
QuickLook qlmanage -t (33 PNGs) + qlmanage -p (4s Aqua): 0 stall, 0 0xE00002C7, 0 deferral timeout, 0 fence timeout
Preview.app 15 PNGs open/close:  sys_uc 41->41, 0 stall, 0 0xE00002C7, 0 fence timeout, recoveryCount=0
```

Post-suite state (02:16:00 to 02:30:54):
- Zero stalling for detach from IntelAccelerator, 0xE00002C7, deferral block timed out, timed out fence, synchronize timed out, failed to act on a ping, Flow_QT0, transaction timed out, or GPU hang/reset/restart events.
- IntelAccelerator recoveryCount = 0; IGAccelSharedUserClient = 41.
- disk0s1 Mounted: No.
- No real app/service crashes in DiagnosticReports after 02:16:00 (only earlier test-harness crashes and aborted standalone test_vt_av1 missing @rpath/XeAV1.dylib at 02:21:45).

## 5. WindowServer, Firefox, and VTDecoder log audit (2026-12-28 19:00 - 2026-12-29 02:16)

1,004 matching lines bucketed by half-hour:

| Bucket | tx_to | fence_to | sync_to | ping_to | stall | 0xE00002C7 | Flow_QT0 |
|---|---:|---:|---:|---:|---:|---:|---:|
| 19:00 | 51 | 0 | 0 | 0 | 3 | 0 | 0 |
| 19:30 | 41 | 0 | 0 | 0 | 0 | 0 | 0 |
| 20:00 | 69 | 21 | 0 | 2 | 127 | 30 | 0 |
| 20:30 | 22 | 0 | 0 | 0 | 0 | 0 | 0 |
| 21:00 | 54 | 0 | 0 | 2 | 0 | 0 | 0 |
| 21:30 | 50 | 0 | 0 | 0 | 0 | 0 | 0 |
| 22:00 | 51 | 0 | 0 | 0 | 0 | 0 | 0 |
| 22:30 | 45 | 0 | 0 | 0 | 7 | 1 | 1 |
| 23:00 | 36 | 0 | 0 | 0 | 18 | 0 | 0 |
| 23:30 | 29 | 0 | 0 | 1 | 2 | 0 | 2 |
| 00:00 | 64 | 19 | 0 | 0 | 109 | 10 | 8 |
| 00:30 | 12 | 1 | 3 | 0 | 15 | 1 | 0 |
| 01:00 | 13 | 0 | 0 | 0 | 0 | 0 | 0 |
| 01:30 | 12 | 4 | 0 | 1 | 54 | 3 | 5 |
| 02:00 | 3 | 0 | 0 | 0 | 0 | 0 | 1 |

Findings:
1. timed out fence (45/45), 0xE00002C7 (45/45), and Flow_QT0::physicalAcceleratorDispose (17/17) correlate strictly with buckets that had stalling for detach from IntelAccelerator. Whenever stall=0, fence=0, sync=0, and 0xE00002C7=0. Flow_QT0 fires ~15.0 s after XPC_ERROR_CONNECTION_INTERRUPTED (matching the 15 s XNU stalling for detach wait).
2. WindowServer transaction timed out (552 total) is independent of GPU stalls (e.g., 19:30 tx=41/stall=0, 21:00 tx=54/stall=0, and 02:09-02:11 after Firefox exited alongside WhatsApp FuseBoard:SkyBridge occluded/visible/hidden transitions). recoveryCount stayed 0.
3. Firefox GPU Helper denied lookups (com.apple.dock.fullscreen, com.apple.coredrag) are standard macOS sandbox restrictions on the Firefox GPU process, not GPU/Hackintosh driver bugs.
4. kernel task_info(flavor=22) task_info_count=90 > TASK_VM_INFO_COUNT=89 is a Sonoma 14.8.9 warning for apps built against SDK 27.x. Both Firefox 162.0.2 (sdk 27.2.0) and WhatsApp (sdk 27.0.0) emit it; harmless and not driver-patchable.

## 6. Known open items and honest gaps

1. XeAV1 and XeVPx cold-start before Metal loads: in a fresh non-Metal process, AV1 attempt 0 returns -12906 before succeeding on attempt 1 (calling MTLCopyAllDevices() first yields status=0 on attempt 0). For VP9 and VP8, all 3 attempts returned -12906 until MTLDriver loaded XeVPxLdr in that process. GUI apps (Chrome, Preview, QuickLook) load Metal first so this only affects cold CLI callers.
2. Note on non-interactive Metal CLI tools: MTLCreateSystemDefaultDevice() returns nil in non-interactive SSH shells on Sonoma 14.8.9 (MTLCopyAllDevices() returns the 1 Intel GPU cleanly).
3. VP9 full frame pixel decode: VP9_p0_0f_x30 verified HW session creation and 0 leaks (hw=1, +0), not full decoded VP9 bitstream output in this session.
4. cap[15] (0x80/0x2, AVD Error: ME not loaded): returns cs=7 with leaked_uc=1 (0 heap leaks). Not hit during normal H.264/HEVC/AV1/VP9/MPEG2/MPEG4/VC1 playback; 8 occurrences of "ME not loaded" appeared in the boot log scan (likely from our cap[15] audit runs and/or log-predicate echoes, not individually filtered).
5. cap[20] (0x1/0x400): returned cs=0 np=0 in the synthetic harness, so its cleanup path was verified for non-crash/no-mismatch rather than with a live allocated slot.
6. Sandbox: MTLCompilerService deny(1) ... /Library/GPUBundles/XeCompilerAdapter.bundle/Contents/MacOS/{adapter.dylib,libigc-tgl.dylib,runtime.igc64.bc} still logs whenever Metal compiles shaders. It did not block 30/30 shader compiles, compute, MPS, CoreImage, or Vision OCR.
7. Separate paused items outside this patch: YouTube AV1 4x2-tile corruption (HmntX1uDjKs), XeVPx full audit.
8. Real-world checks still pending user usage: sleep/wake cycles and multi-hour Firefox + Chrome + rapid QuickLook/Preview session after installing VALeakFix.
9. Upstream report candidate: all 5 bugs in AppleIntelTGLGraphicsVADriver 16.0.32 (0.4.6) are cleanly reproducible and suitable for filing against b00t0x/WhateverXe-Graphics.
