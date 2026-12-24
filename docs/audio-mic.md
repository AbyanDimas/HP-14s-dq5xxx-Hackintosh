# Audio and Internal Mic (ALC236 + TGLDmic)

Hardware (from ACPI-Linux-Dumps/Linux-Dumps/):
- Controller: Intel Alder Lake PCH-P HD Audio (8086:51c8, rev 01, subsys 103c:8a1f)
- Codec: Realtek ALC236 (0x10EC0236): speakers 0x14, headphones 0x21, combo mic 0x19
- Internal Mic: 2-channel DMIC defined in ACPI NHLT (nhlt.dat, sof-dmesg.txt)

## Analog audio (AppleALC 1.9.9 + Lilu 1.7.3 16 KiB)

DeviceProperties -> Add:
```text
PciRoot(0x0)/Pci(0x1f,0x3) -> layout-id = <62000000> (98)
```

[AppleALC 1.9.9](https://github.com/AbyanDimas/AppleALC) adds custom ALC236 layout-id 98 for HP 14s-dq5xxx (103c:8a1f, SOF DMIC, no 0x12 internal mic).

### Solved root cause: missing Built-in Output and Apple TV / QuickTime errors

Earlier boots with multiple Lilu plugins active failed to expose Built-in Output (causing Apple TV AVCFPlayerItemStatusFailed err=-11800 and QuickTime -66680) and also blocked TGLDmic (GCTL=0x00000000). dmesg with -alcdbg proved why:
```text
AppleALC alc: @ (DBG) found supported Realtek ALC236 codec revision 0x100002
AppleALC alc: @ (DBG) applying patch 10 for 14 kext (com.apple.driver.AppleHDA)
Lilu patcher: @ not enough executable memory requested 4114 have 4096
Lilu patcher: @ not enough executable memory requested 4134 have 4096
Lilu patcher: @ not enough executable memory requested 4154 have 4096
Lilu patcher: @ not enough executable memory requested 4174 have 4096
```

Stock Lilu 1.7.2 uses a static 4096-byte KernelPatcher::tempExecutableMemory buffer. With WhateverXe, XeAV1, XeVPx, XeDRMFix, HPCamFix, BlueToolFixup, RealtekBTPatcher, and AppleALC loaded together, AppleALC's last 4 hooks on AppleHDA failed to install, so AppleHDADriver fell back to stock layout7.xml.zlib (15073 B) instead of layout98.xml.zlib (3910 B).

Fix (two parts):
1. [Lilu 1.7.3 (16 KiB trampoline)](https://github.com/AbyanDimas/Lilu/releases/tag/v1.7.3-hp14s.16k) raises TempExecutableMemorySize from 4096 to 16384 bytes (159/159 export parity vs 1.7.2, 0 non-kernel undefined symbols).
2. UEFI -> Audio -> DisconnectHda = True speeds AppleHDAController init from 13,642 ms down to ~275 ms.

Result verified live on internal EFI: Built-in Output (2ch) is default output, Internal Microphone (2ch 48 kHz) is default input, and zero "not enough executable memory" errors appear in logs.

## Internal DMIC array (TGLDmic-Enhanced 0.5.5)

Alder Lake internal DMICs route through the Intel audio DSP (NHLT) rather than Realtek HDA pins. Built from fork [AbyanDimas/TGLDmic-Enhanced](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.5-hp14s) (upstream rodrigosalesf/TGLDmic-Enhanced):
- HP subsystem ID 0x8a1f103cu (103c:8a1f) added in Enhanced::adlBootCandidate().
- kSafetyOffset bumped 256 -> 512 frames, gain range -12 to +18 dB (default +10 dB).
- 0.5.5 adds S0ix/CRST=0 recovery without DMA quarantine and pre-allocated <4GB DMA buffers.
- Live SHA-256: ee6043c43ce4061df0c0ef9a819b0a27f13537a7ed99f45ba89ac1927e54d5d9, paired with boot-arg -tgldmicadlsvc.
- Verified live across sleep/wake: sof-adl.ri reaches FW_READY in 13.7 ms, 20/20 IPC OK, clean capture and teardown both before and after wake.
- Note: avconferenced sandbox denials on /Library/Audio/Plug-Ins/HAL/TGLDmic.driver are standard macOS HAL sandbox noise and do not break capture.

## Boot chime status

UEFI -> Audio keeps PlayChime = Enabled, MaximumGain = -15, MinimumAssistGain = -30, SetupDelay = 0, and DisconnectHda = True on internal EFI. AudioDxe.efi and OCEFIAudio_VoiceOver_Boot.mp3 are valid, and NVRAM has no StartupMute, yet boot chime remained silent during testing (OpenCore.efi is a RELEASE build so OCAU: debug lines are not printed; switching USB OpenCore.efi to DEBUG was declined).

## Brightness keys

HP brightness keys use ACPI rename Notify GFX0.DD1F -> DD02 (Count = 2) with SSDT-PNLF.aml and BrightnessKeys.kext 1.0.3.

## External HDMI audio (paused / draft)

Intel Display Audio (0x8086281c on Codec 2) does not bind out of the box on Sonoma AppleHDA 540.3. Exploratory -wex-hdmi-audio work stays paused in [docs/drafts/hdmi-audio.md](drafts/hdmi-audio.md) to protect ALC236 stability.
