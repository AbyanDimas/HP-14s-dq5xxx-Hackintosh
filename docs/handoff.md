# Session Handoff and Verified Baseline (v4.4.0 + 2026-12-29 sync)

This page is the full technical baseline for HP Laptop 14s-dq5xxx as of 2026-12-29 (internal EFI disk0s1 started from v4.4.0 on 2026-12-24 and promoted TGLDmic 0.5.6 + HP14SAudioTapFix 1.0.0 on 2026-12-28; userspace /Library/GPUBundles received XeAV1/XeVPx Dec 25 rebuilds and VALeakFix on Dec 29). It exists so a fresh session can verify state immediately without re-debugging solved issues or guessing.

## 1. Target hardware and OS

- Laptop: HP Laptop 14s-dq5xxx, Board 8A1F (103c:8a1f), BIOS F.22
- CPU: Intel Core i3-1215U (Alder Lake-U, 2P + 4E, CPUID 906A4, 8 logical CPUs via CpuTopologyRebuild 2.0.2)
- RAM: 16 GB DDR4-3200
- iGPU / Panel: Intel UHD Graphics 8086:46b3 rev 0x0c (64 EU), AUO eDP 1920x1080 scaled 1600x900 @ 60 Hz, Metal 2, 1536 MB
- Storage: SK hynix BC901 256 GB NVMe (1c5c:1d59, x4 8.0 GT/s, TRIM enabled)
- Wi-Fi / BT: Realtek RTL8822CE PCIe 10ec:c822 (01:00.0) + USB BT 0bda:b00c (HS10, firmware v55650 c11110)
- Audio / Mic: Realtek ALC236 (8086:51c8, layout-id 98) + 2ch Intel DSP DMIC (NHLT)
- Camera: HP TrueVision HD Camera 0408:536c (HS03)
- Input: PS/2 keyboard (HPQ8001, PNP0303) + Synaptics SYNA32C5 I2C touchpad (06CB:CD50, GPIO pin 6)
- Battery: HP HT03XL (L11119-855, 3620 mAh design, ~2427 mAh full, 62 cycles, Service Recommended)
- OS / Bootloader: macOS Sonoma 14.8.9 (23J631), OpenCore 1.0.8 (RELEASE), SMBIOS MacBookPro16,2 (cleared in git/releases)

## 2. Repository and release map

Own repos (issues disabled, discussions disabled, branch protection enabled, no force-push or deletion):
- HP-14s-dq5xxx-Hackintosh (branch dev, v4.4.0, sanitized EFI + CI verify-config / verify-security / verify-docs / release-efi)
- HP14SSMC (main, v1.1.3)
- XeDRMFix (main, v1.1.2)
- HPCamFix (main, v1.2.2)
- XeAV1 (main, v1.0.5)
- XeVPx (main, v1.2.2)

Forks:
- AirPort-RTW (hp14s-1.3.1b5, v1.3.1b5-hp14s.8) — upstream JoMei9019-real/AirPort-RTW
- Realtek-AirPort-Family (main, v2.0.0-hp14s, disabled rollback) — upstream xnoah222/Realtek-AirPort-Family
- RealtekBluetoothFirmware (hp14s-btp-1.1.0, v1.1.0-hp14s on internal EFI; feat/safety-hardening-and-hci-tests open as upstream [PR #4](https://github.com/Nguyen12345tt/RealtekBluetoothFirmware/pull/4) on v1.0.3 / 0319e7d) — upstream Nguyen12345tt/RealtekBluetoothFirmware
- BrcmPatchRAM (hp14s-2.7.3-apfs1: v2.7.3-apfs1 + Dec 25 UVC/SCO/WBS commit tested on USB only; master 0b2ec47 kept intact) — upstream acidanthera/BrcmPatchRAM
- Lilu (hp14s-1.7.3-16k, v1.7.3-hp14s.16k) — upstream acidanthera/Lilu
- WhateverXe (hp14s-0.9.0 & main, v0.9.2-hp14s.2) — upstream b00t0x/WhateverXe
- VirtualSMC (master, v1.3.9-hp14s) — upstream acidanthera/VirtualSMC
- S0ixStandby (hp14s-0.10.22, v0.10.22-hp14s.1) — upstream labrouss/S0ixStandby
- TGLDmic-Enhanced (main, v0.5.6-hp14s) — upstream rodrigosalesf/TGLDmic-Enhanced
- AppleALC (master, layout-id 98) — upstream acidanthera/AppleALC

## 3. Promoted internal EFI (disk0s1) SHA-256 baseline

- EFI/OC/ACPI/SSDT-HP14S-THRM.aml: 1b2870286e3753824244c1119284ff5ab10d559c58af3c8a1d875fcff1a0e5c7
- AirPortRTW.kext binary: a103f681f3a2f77146d6beae3517d2894c3adfa1ebdaa2b3b358f2525a2e21eb
- BlueToolFixup.kext binary (internal EFI): 4836cd166e62776e40d33896791a054b084b43040b5f7932cbbb296d73dd10d3
- HP14SAudioTapFix.kext binary (Kernel->Add[21]): 594b25d53dac93893d46f5332aed4ee6b0fd0ba4e99f3b57f6df4c3bd9c4e451
- HP14SSMC.kext binary: f7c95c52c74cdd36882d735221e07afc6261942bf1a132691a04c3aa45f4804e
- HPCamFix.kext binary: b9461c7af189b72a0615787f899bbea2f926bd4f0933568f77fe0d61ec354cb1
- Lilu.kext binary: c5bfab5f5af64263343c367cb6c426c5f43c417ac2aa9a6cc2b04161766ea57d
- RealtekBTPatcher.kext binary: 0b55b2e50fc833ab3d7d8c90f451db9b4c27de21dc3080524e99d84509ee1413
- RealtekBluetoothFirmware.kext binary: ca4cd724c60dfe719c21651651be0ea9b784bf72ec2385bfb19116638d09118c
- S0ixStandby.kext binary: 53846785c937c1c78a9a2174ff1715ea6813e488848a074472f3141e7ceac308
- SMCProcessor.kext binary: c36aa2ff5c8843786cce4e96fea95afa019159068b0c3469054cff21841bcdbc
- TGLDmic.kext 0.5.6 binary: 51b630756080e01bac0764eeedd54235ff5ad832fc2504f5d97933bcac4294fb
- WhateverXe.kext binary: 388f3c633e714e8c4bf72389187e10aef1538f8bf58a40ae0ee61e98d600ddc1
- XeAV1.kext binary: b295135cecebbcffb175e2e24576d0997c6951ec656185a0a24d72e2bae2f4b5
- XeDRMFix.kext binary: 1a3b806f468f1109b487a8b140d3dad5a40fcf48b2eaea6c0ac00bddc54a7a85
- XeVPx.kext binary: 683c1d5e8bb47febbbe89c9fff521b1c2aaed347bca256e8720629dd571265a9
- AirPort_RTW88.kext binary (disabled rollback): 3e15b85ebb2b1c80da2a75612c0e83e4162da423b98bcf4ea36d9882d5f813f4

Userspace /Library changes (outside ESP):
- TGLDmic.driver 0.5.6: b294c6dcff931a82dbdf139519e4b190af721e2fdf0f1e2b0548facb93787025
- XeAV1.bundle (2026-12-25): 5cdf1dd4bc49004aa85652f043a71d0effb59f36613cbdc089d9a77c7ab12cfc
- XeVPx.bundle (2026-12-25): 4b64f51fb3da71337d9e4d7a2d581c635ebc44f788fcd9a19cb0989cd078ee3f
- AppleIntelTGLGraphicsVADriver.bundle VALeakFix (2026-12-29): see [docs/drafts/vadriver-leak-fix.md](drafts/vadriver-leak-fix.md)

Production boot-args (26 unique tokens, zero debug flags):
```text
-allow3d -disablegfxfirmware -igfxdvmt -s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -tgldmicadlsvc -btlfxboardid -btlfxallowanyaddr -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells -s0ixecwake -s0ixd3 -s0ixd3sleep -s0ixlpssd3 -s0ixtpmidle -s0ixwifipm -s0ixecfilter -s0ixrtwpm lilucpu=16 -wex-d13-dither rtwcc=ID ps2kbdonly=1 -rtwnoawdlhop
```

Production OpenCore state: Misc.Boot.ShowPicker = False, Misc.Debug Target/AppleDebug/ApplePanic/DisableWatchDog = all off, DebugEnhancer.kext disabled, UEFI.Audio.DisconnectHda = True, PlayChime = Enabled, MaximumGain = -15, MinimumAssistGain = -30, SetupDelay = 0.

## 4. Solved root causes (do not re-debug)

1. bluetoothd SIGBUS crash loop: APFS decmpfs error 94 on UF_COMPRESSED /usr/sbin/bluetoothd chunk 0x184000 (BlueToolFixup patch at 0x1867c0). Fixed by BlueToolFixup 2.7.3-apfs1 PageGuard.
2. WindowServer SIGBUS crash on logout (2026-12-24 00:57): identical APFS decmpfs error 94 on dyld_shared_cache_x86_64h chunk 0x5ca4000 (XeDRMFix SkyLight patch 0x5ca4adf). Fixed by XeDRMFix 1.1.2 PageGuard; same preventive fix applied in HPCamFix 1.2.2 for CMIOBaseUnits / AVFCapture.
3. Missing Built-in Output, Apple TV err -11800, QuickTime -66680: Lilu 1.7.2 static 4096 B trampoline overflowed at 4114..4174 B, blocking AppleALC's final 4 AppleHDA hooks so AppleHDA loaded stock layout7.xml.zlib (15073 B) instead of layout98.xml.zlib (3910 B). Fixed by Lilu 1.7.3 (16384 B) + DisconnectHda = True.
4. Apple TV 8.05 s network stall: background AirPortRTW full-channel scan fired while strong on 5 GHz. Fixed in hp14s.4 (skip scan when 5 GHz RSSI >= -65 dBm).
5. Wi-Fi disconnect/reconnect (5.1 s offline): router sent 802.11v BTM mode 7 downgrading 5 GHz -> 2.4 GHz. Fixed in hp14s.5 (reject non-5 GHz BTM when 5 GHz RSSI >= -65 dBm).
6. Hidden Wi-Fi "network could not be found" while connected: three AirPortRTW layers blocked directed scans while connected. Fixed in hp14s.8 (allowConnectedDirectedScan, 22 active channels in ID, 3 s cooldown).
7. Speedtest upload TX_QUEUE_DROPS: Sonoma bypasses outputStart() and feeds IOOutputQueue directly; ring stall 96/128 starved 255-slot BE ring. Fixed in hp14s.7 (stall=32, resume=64, queue=2048) + -rtwnoawdlhop (62.3% fewer drops/100k pkts, 0 ring leaks).
8. SMCProcessor 0.00 W RAPL flicker: concurrent Stats/HWMonitorSMC2 reads hit energyAfter == energyBefore before the 500 ms updateCounters tick. Fixed in SMCProcessor 1.3.9.
9. Missing fan metadata and secondary temp sensor: fixed by HP14SSMC 1.1.3 (F0ID/F0Md/F0Mn/F0Mx/F0Tg, TA0P, TS0P, 2-sample debounce, no F0Ac collision with SMCSuperIO).
10. S0ixStandby 0.10.22 regression check: upstream dropped -s0ixrtwpm and -s0ixd3sleep; both were ported into 0.10.22-hp14s.1 with read-only RTL8822CE L1SS diagnostics.
11. Mic vanishing after reboot (2026-12-28): both PCI 00:16.0 (HECI) and Intel PTT/TPM CRB disappeared together; full S5 shutdown restored both. TGLDmic 0.5.6 adds explicit 00:16.0 checks, ROM_ERROR decode, retry backoff, and systemWillShutdown cleanup.
12. VoiceProcessingIO / WhatsApp call overload (2026-12-25/28): AppleHDA virtual tap stream offered 44.1 kHz before 48 kHz; HP14SAudioTapFix 1.0.0 keeps it aligned to 48 kHz (returns original uint32_t to avoid assertion line 7600).
13. Finder/Preview/WindowServer GPU stalls (2026-12-29): AppleIntelTGLGraphicsVADriver 16.0.32 leaked IGAccelSharedUserClient across 4 wrapper destructors plus HEVC surface dec+0x5250 (reaching 1,016/1,024 IntelAccelerator children). Fixed via VALeakFix (system count 170 -> 41, zero stalls/0xE00002C7/fence timeouts).
14. VP8 250/250 corrupt frames & pitch align (2026-12-25): fixed via XeVPx KfYModeProb/KfUVModeProb + 128-byte pitch alignment and XeAV1 shift UB fix + 128-byte pitch alignment + IOObjectRelease lifetime fix.

## 5. Redacted live snapshot (internal EFI boot 2026-12-24 13:19 -> post-sleep 13:26)

```text
macOS 14.8.9 (23J631), 37 3rd-party kexts loaded, DebugEnhancer NOT loaded, disk0s1 Mounted: No
swap: 0.00M / 0.00M   CPU_Speed_Limit=100   WindowServer PID=165   bluetoothd PID=159
Crash reports after 13:18:51 reboot stall: 0
kernel hash_mismatch / decmpfs / SIGBUS / not enough executable / GPU Hang / GPU Restart: 0

AirPortRTW 1.3.1b5-hp14s.8: status=active, REGD_ALPHA2=ID, CHAN_WIDTH_MHZ=20,
  PEER_HT/VHT=Yes, COEX_EFUSE=Yes, COEX_BT_LINK=Yes, COEX_MAINT_RUNS=201,
  TX_BE_POSTED=13272 == RECLAIMED=13272, TX_QUEUE_DROPS=76 (stable),
  TX_STALL_RING/SCAN/AWDL=0, RX_ALLOC_DROPS=0, DMA_RX_SYNC_DROPS=0,
  awdl_hops_disabled=1, awdl_hops_blocked=11189, awdl_hops_performed=1, wake_generation=1

Bluetooth (post-sleep, earbuds connected HFP/AVRCP/A2DP/GATT/ACL, MAC redacted):
  State=On, THIRD_PARTY_DONGLE, v55650 c11110, RandomAddrValid=Yes, RandomAddrSet=1,
  Resets=3, CancelFix=Yes, DisconnCount=0, BlueToolFixup Evictions=4, EvictionErrors=0

PageGuard & GPU:
  XeDRMFix 1.1.2: Active=Yes, PatchedPages=2, Evictions=2, Err=0, KE1Hits=3, WSYUVHits=1
  HPCamFix 1.2.2: Active=Yes, PatchedPages=1, Evictions=0, Err=0, HP TrueVision HD Camera OK
  WhateverXe 0.9.2: TGLHangFixGate=Yes, WEXDisplay13DitherEnabled=Yes, curPipeMisc=0x1800050
  XeAV1 1.0.5 Supported=Yes, XeVPx 1.2.2 Supported=Yes, IntelAccelerator recoveryCount=0

Audio / SMC / Sleep:
  Built-in Output & Internal Microphone present; BT earbuds active as default I/O
  HP14SSMC 1.1.3: Fan=5393, PeriodCheck=5393, Peak=5454, TA0P=58C, TS0P=51C, Glitch=0, Err=0
  SMCProcessor 1.3.9: HP14SRaplFix=Yes, PC0C 0.50->2.19->5.41 W, PCPR 4.56->5.92->10.22 W
  S0ixStandby 0.10.22: sleep 29s (19%->19%), type=7, DSM=Yes, PC10=99%, GPU retained,
    HDA D3/D3, LPSS D3, 0 ignored wakes, SLP_S0 blocker=("SPB"), residency=0 us
```

## 6. Safety rules and quick verification checklist

- Never commit real SMBIOS values (SystemSerialNumber, MLB, SystemUUID, ROM), passwords, Wi-Fi SSIDs/BSSIDs, MAC addresses, or local IPs. Run `python3 .github/scripts/verify_efi.py` before pushing.
- Always test risky EFI/kext changes on USB OPENCORE first, back up live ESP files before overwriting, verify SHA-256 byte-for-byte after copy, check zero AppleDouble (._*) files, verify disk0s1 is Mounted: No, and get explicit user approval before rebooting.
- Rollback paths: boot from untouched USB OPENCORE (F9), restore from local Desktop backup, or toggle AirPort_RTW88.kext ON and AirPortRTW.kext OFF in config.plist.
- Never add -s0ixacnortc on BIOS F.22 (causes CMOS 502 reset). Do not enable s0ixtrace= casually.
- Keep `Lilu` trampoline at 16384 B when modifying Lilu plugins; check `nm` entrypoints, `nm -u`, `otool -hv`, and `plutil -lint` on every built kext.
- Useful subsystem docs: [networking.md](networking.md), [graphics.md](graphics.md), [audio-mic.md](audio-mic.md), [sleep-power-thermal.md](sleep-power-thermal.md), [input-usb-battery.md](input-usb-battery.md), [roadmap.md](roadmap.md).
