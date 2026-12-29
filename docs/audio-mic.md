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

## Internal DMIC array (TGLDmic-Enhanced 0.5.6)

Alder Lake internal DMICs route through the Intel audio DSP (NHLT) rather than Realtek HDA pins. Built from fork [AbyanDimas/TGLDmic-Enhanced](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.6-hp14s) (upstream rodrigosalesf/TGLDmic-Enhanced):
- HP subsystem ID 0x8a1f103cu (103c:8a1f) added in Enhanced::adlBootCandidate(), cross-checked against HP 14s Linux SOF IPC3 trace (31/31 PCM opcodes, ABI 3:22:1, bufsize 0x10000, period 0x4000, periods 4).
- kSafetyOffset bumped 256 -> 512 frames, gain range -12 to +18 dB (default +10 dB).
- 0.5.5 added S0ix/CRST=0 recovery without DMA quarantine and pre-allocated <4GB DMA buffers.
- 0.5.6 (promoted to internal EFI disk0s1 and /Library/Audio/Plug-Ins/HAL/TGLDmic.driver on 2026-12-28):
  - Detects PCI 00:16.0 (HECI 8086:51e0) in tryInit() and before DSP power-up in bootDsp(), decodes ROM_STATUS / ROM_ERROR (including 0x06000021 CSE_IPC_RESET_PHASE_1 / CSE_CSR), and exports CSME/HECI properties in IORegistry.
  - Adds 10s -> 30s -> 60s retry backoff in gatedStart() before holdPower() when CSME is absent or hung.
  - Overrides systemWillShutdown() for clean S5 teardown (corePowerDown + restorePciAfterPowerOff for DEVC/PGCTL/CGCTL and EM2 when D0/GCTL=1) and fixes missing releasePower() on quarantine paths.
  - HAL 0.5.6 shows backend state in the device name, throttles error logs to 15 s, uses %{public}s, and labels 0xe00002c5 as exclusive access.
- Live SHA-256: TGLDmic.kext 51b630756080e01bac0764eeedd54235ff5ad832fc2504f5d97933bcac4294fb (Info.plist ab6855afa1051c918d5cee6b2db7cd6dee8d0eaf850c931dfd64ad5a0231222a), TGLDmic.driver b294c6dcff931a82dbdf139519e4b190af721e2fdf0f1e2b0548facb93787025, paired with boot-arg -tgldmicadlsvc.
- Verified live on internal EFI (2026-12-28 15:51): HECI 00:16.0 present (PCI 8086:51e0), CSMEState="ok", 3 consecutive OK FW_READY cycles (15.30 ms -> 14.18 ms -> 11.24 ms), clean idle teardown (ADSPCS 0x00000f0f, GCTL 0x00000101), and RTAID input rms -31.5 / peak -4.0 dBFS (-31.0 / -0.35 dBFS). One initial startup sample read rms -0.96 / peak -0.28 dBFS.
- Sleep/wake verified on USB prior to promotion: PC10=99%, HDA D3 clean, drops=0, SOF re-boot in 14.22 ms with 20/20 IPC OK.
- Earlier mic failure coincided with both 00:16.0 and Intel PTT/TPM CRB disappearing from PCI/ACPI; a full S5 shutdown restored both, confirming a hardware/BIOS CSME hang.
- Note: avconferenced sandbox denials on /Library/Audio/Plug-Ins/HAL/TGLDmic.driver are standard macOS HAL sandbox noise and do not break capture.

## Call echo-cancellation tap alignment (HP14SAudioTapFix 1.0.0)

Source and notes live in [Post-Install/HP14SAudioTapFix](../Post-Install/HP14SAudioTapFix/README.md).
- Promoted to internal EFI disk0s1 at Kernel->Add[21] (after AppleALC.kext, MinKernel 23.0.0).
- Binary SHA-256: 594b25d53dac93893d46f5332aed4ee6b0fd0ba4e99f3b57f6df4c3bd9c4e451.
- Keeps AppleHDA virtual tap stream (IOAudioStreamTap = 1) at 48 kHz (omits 44.1 kHz when 48 kHz is present) to avoid VoiceProcessorV3 44.1/48 kHz overload (dropped 5 s VoiceProcessingIO overloads from 147-371 to 0 on USB boot #2). Escape hatches: -hp14saudiotapkeep44, -hp14saudiotapoff.

## Boot chime status

UEFI -> Audio keeps PlayChime = Enabled, MaximumGain = -15, MinimumAssistGain = -30, SetupDelay = 0, and DisconnectHda = True on internal EFI. AudioDxe.efi and OCEFIAudio_VoiceOver_Boot.mp3 are valid, and NVRAM has no StartupMute, yet boot chime remained silent during testing (OpenCore.efi is a RELEASE build so OCAU: debug lines are not printed; switching USB OpenCore.efi to DEBUG was declined).

## Brightness keys

HP brightness keys use ACPI rename Notify GFX0.DD1F -> DD02 (Count = 2) with SSDT-PNLF.aml and BrightnessKeys.kext 1.0.3.

## External HDMI audio (paused / draft)

Intel Display Audio (0x8086281c on Codec 2) does not bind out of the box on Sonoma AppleHDA 540.3. Exploratory -wex-hdmi-audio work stays paused in [docs/drafts/hdmi-audio.md](drafts/hdmi-audio.md) to protect ALC236 stability.
