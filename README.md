# HP-14s-dq5xxx-Hackintosh

Personal OpenCore 1.0.8 EFI and notes for HP Laptop 14s-dq5xxx (Board 8A1F, BIOS F.22, Core i3-1215U, Intel UHD 8086:46b3, Realtek RTL8822CE) running macOS Sonoma 14.8.9 (23J631).

> [!WARNING]
> Personal hobby project only. Issues and pull requests are disabled, this EFI is not meant for general installation, and there is no warranty or liability for hardware or data damage. All SMBIOS identifiers (SystemSerialNumber, MLB, SystemUUID, ROM) have been cleared from config.plist and every release zip.

## Proof of Concept (macOS Sonoma 14.8.9 / 23J631)

![macOS Sonoma 14.8.9 on HP 14s-dq5xxx](14.x/14.8.9/screenshot.png)

## Links

* OpenCore configuration notes: [INSTALLATION_GUIDE_OPENCORE.md](INSTALLATION_GUIDE_OPENCORE.md)
* Post-install packages and scripts: [Post-Install/README.md](Post-Install/README.md)
* Raw ACPI and Linux dumps: [ACPI-Linux-Dumps/](ACPI-Linux-Dumps)
* Technical notes in docs/:
  * [Session Handoff & Verified Baseline (v4.4.0)](docs/handoff.md)
  * [Networking & Bluetooth (RTL8822CE)](docs/networking.md)
  * [Graphics, VideoToolbox & Metal (WhateverXe)](docs/graphics.md)
  * [Audio & Internal Mic (ALC236 + TGLDmic)](docs/audio-mic.md)
  * [Sleep, Deep Idle (S0ix) & Thermal](docs/sleep-power-thermal.md)
  * [Input, USB Map, Battery & Sensors](docs/input-usb-battery.md)
  * [Pending Improvements & Known Issues](docs/roadmap.md)

## Hardware & Status

| Component | Spec | Status | Driver / Notes |
| :--- | :--- | :--- | :--- |
| Model / Board | HP Laptop 14s-dq5xxx (8A1F, BIOS F.22) | Working | MacBookPro16,2 SMBIOS, OpenCore 1.0.8 |
| CPU | Intel Core i3-1215U (2P + 4E, 906A4) | Working | Cpuid1Data/Mask spoof, CpuTopologyRebuild 2.0.2, CpuTscSync 1.1.2, SSDT-PLUG-ALT |
| Memory | 16 GB DDR4-3200 (SK Hynix + Nanya) | Working | Native |
| iGPU | Intel UHD Graphics (8086:46b3, rev 0x0c, 64 EU) | Working | WhateverXe 0.9.2-hp14s.2 (`-wex-d13-dither`) + WhateverXe-Graphics-0.4.6.pkg (Metal 2, 1536 MB) |
| VideoToolbox | H.264 encode/decode, HEVC, VP9, VP8 & AV1 decode | Working | TGLCodechalPitchFix + TGLContextTeardownBarrier; VP9 (`'vp09'`) & VP8 (`'vp08'`) HW decode via [XeVPx](https://github.com/AbyanDimas/XeVPx/releases/tag/v1.2.2) (`XeVPx.kext 1.2.2`); AV1 (`'av01'`) HW decode via [XeAV1](https://github.com/AbyanDimas/XeAV1/releases/tag/v1.0.5) (`XeAV1.kext 1.0.5`) |
| DRM / APFS Guard | AppleGVA & SkyLight fallback | Working | [XeDRMFix 1.1.2](https://github.com/AbyanDimas/XeDRMFix/releases/tag/v1.1.2) (`PageGuard 1.1.2-apfs1`, prevents `decmpfs error 94` / `SIGBUS`) |
| External HDMI | HDMI video output | Working | Glitch-free hotplug/modeset via WhateverXe Display13 DBuf/WM/MBUS & 8bpc HDMI EDID patches (HDMI audio WIP/paused: [draft](docs/drafts/hdmi-audio.md)) |
| NVMe | SK hynix BC901 256 GB (1c5c:1d59, x4 8.0 GT/s) | Working | NVMeFix 1.1.3 (TRIM enabled) |
| Wi-Fi | Realtek RTL8822CE PCIe (10ec:c822) | Working | [AirPortRTW 1.3.1b5-hp14s.8](https://github.com/AbyanDimas/AirPort-RTW/releases/tag/v1.3.1b5-hp14s.8) (`rtwcc=ID`, `-rtwnoawdlhop`, hidden-SSID directed scan, BTM 5 GHz guard, TX tuning) + IOSkywalkFamily block + IO80211FamilyLegacy (`AirPort_RTW88` kept disabled as rollback) |
| Bluetooth | Realtek USB Radio (0bda:b00c) | Working | [RealtekBluetoothFirmware 1.0.0 + RealtekBTPatcher 1.1.0](https://github.com/AbyanDimas/RealtekBluetoothFirmware/releases/tag/v1.1.0-hp14s) + [BlueToolFixup 2.7.3-apfs1](https://github.com/AbyanDimas/BrcmPatchRAM/releases/tag/v2.7.3-apfs1) (`PageGuard` fixes `bluetoothd` `SIGBUS`) |
| Audio | Realtek ALC236 (0x10EC0236 / 103c:8a1f) | Working | [AppleALC 1.9.9](https://github.com/AbyanDimas/AppleALC) (`layout-id 98`) + [Lilu 1.7.3 `16 KiB`](https://github.com/AbyanDimas/Lilu/releases/tag/v1.7.3-hp14s.16k) (`DisconnectHda=True`) |
| Internal Mic | 2ch Intel DSP DMIC (NHLT) | Working | [TGLDmic-Enhanced 0.5.6](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.6-hp14s) (`-tgldmicadlsvc`) + [HP14SAudioTapFix 1.0.0](Post-Install/HP14SAudioTapFix/README.md) |
| Touchpad | Synaptics SYNA32C5 (06CB:CD50, I2C) | Working | VoodooI2C 2.9.1 + VoodooI2CHID + VoodooGPIO (GPIO interrupt pin 6) |
| Keyboard & Brightness | PS/2 + brightness keys (F2/F3) | Working | VoodooPS2Controller 2.3.7 (`ps2kbdonly=1`) + BrightnessKeys 1.0.3 + GFX0.DD1F -> DD02 rename |
| Camera | HP TrueVision HD Camera (0408:536c) | Working | Mapped on HS03 (USBMap 1.0) + [HPCamFix 1.2.2](https://github.com/AbyanDimas/HPCamFix/releases/tag/v1.2.2) (`PageGuard 1.2.2-apfs1`) |
| USB & Card Reader | 2x USB-A + 1x USB-C + SD slot | Partial | Trimmed USBMap 1.0 (HS01-HS04, HS10, SS01-SS04); RealtekCardReader 0.9.8 + CardReaderFriend 1.0.5 loaded (SD slot & Type-C untested) |
| Battery | HP HT03XL (SMCBatteryManager 1.3.9 + ECEnabler + SSDT-BAT0) | Working | `_Q20 -> XQ20`, `TB0T`, instant AC/charging, EC-glitch debounce, per-cell voltage, Cycle Count, DesignCapacity (3620 mAh), Serial (L11119-855) |
| Sleep / Wake | Modern Standby (S0ix / Deep Idle) | Working | [S0ixStandby 0.10.22-hp14s.1](https://github.com/AbyanDimas/S0ixStandby/releases/tag/v0.10.22-hp14s.1) (`-s0ixd3sleep` + `-s0ixrtwpm` + `RTL8822CE L1SS` diag); PC10 reaches 99%, clean BT/Wi-Fi wake (SLP_S0 blocked by SPB) |
| Sensors & Fan | CPU/EC temps, RAPL power, fan metadata | Working | [SMCProcessor 1.3.9](https://github.com/AbyanDimas/VirtualSMC/releases/tag/v1.3.9-hp14s) (`HP14SRaplFix`), SMCSuperIO 1.3.8 (`F0Ac`), [HP14SSMC 1.1.3](https://github.com/AbyanDimas/HP14SSMC/releases/tag/v1.1.3) (`F0ID/F0Md/F0Mn/F0Mx/F0Tg`, `TA0P`, `TS0P`, WMI telemetry) |

## Forked / Customized Kexts & Packages

| Component | Source / Fork | Notes | Details |
| :--- | :--- | :--- | :--- |
| Lilu.kext 1.7.3 (`16 KiB`) | [AbyanDimas/Lilu](https://github.com/AbyanDimas/Lilu/releases/tag/v1.7.3-hp14s.16k) (fork of [acidanthera/Lilu](https://github.com/acidanthera/Lilu)) | Raises `TempExecutableMemorySize` from `4096` to `16384` bytes to prevent trampoline exhaustion across `AppleALC`, `BlueToolFixup`, `XeDRMFix`, and `HPCamFix` | [docs/audio-mic.md](docs/audio-mic.md) |
| WhateverXe.kext 0.9.2 (`v0.9.2-hp14s.2`) | [AbyanDimas/WhateverXe](https://github.com/AbyanDimas/WhateverXe/releases/tag/v0.9.2-hp14s.2) (fork of [b00t0x/WhateverXe](https://github.com/b00t0x/WhateverXe)) | Atomic `TGLHangFix` telemetry, Display13 spatial dither (`-wex-d13-dither`), smooth BL ramp, S0ix sleep wells (#299), HDMI DBuf/WM/MBUS (#297), 8bpc EDID (#268), `TGLCodechalPitchFix`, `TGLContextTeardownBarrier`, `Wa_14011060649`, `TGLSemKick`, `TGLScanlineKick` | [docs/graphics.md](docs/graphics.md) |
| XeDRMFix.kext 1.1.2 (`v1.1.2`) | [AbyanDimas/XeDRMFix](https://github.com/AbyanDimas/XeDRMFix/releases/tag/v1.1.2) | AppleGVA & SkyLight DRM fallback on Sonoma with APFS `PageGuard 1.1.2-apfs1` (`-xedrmnoevict`, `-xedrmnorevalidate`, `-xedrmfixoff`) | [docs/graphics.md](docs/graphics.md) |
| XeAV1.kext 1.0.5 (`v1.0.5`) | [AbyanDimas/XeAV1](https://github.com/AbyanDimas/XeAV1/releases/tag/v1.0.5) | Hardware AV1 (`'av01'`) VideoToolbox decoder with HDR10/color/CleanAperture metadata, pool property, and sleep/wake recovery | [docs/graphics.md](docs/graphics.md) |
| XeVPx.kext 1.2.2 (`v1.2.2`) | [AbyanDimas/XeVPx](https://github.com/AbyanDimas/XeVPx/releases/tag/v1.2.2) | Hardware VP9 (`'vp09'`) & VP8 (`'vp08'`) VideoToolbox decoder with cached pool, `vpcC` CICP, VP8 color tags, pool property, and sleep/wake recovery | [docs/graphics.md](docs/graphics.md) |
| VP9SigningAnchor.kext 1.0.0 | Custom AMFI anchor config kext (`com.hp14s.VP9SigningAnchor`) | Loads trusted SPKI anchor via AMFIAnchor alongside `b00t0x` for `HP14S VP9 Software Signing` (`XeAV1`, `XeVPx`, and `AppleIntelTGLGraphicsMTLDriver.bundle`) | [docs/graphics.md](docs/graphics.md) |
| AirPortRTW.kext 1.3.1 (`v1.3.1b5-hp14s.8`) | [AbyanDimas/AirPort-RTW](https://github.com/AbyanDimas/AirPort-RTW/releases/tag/v1.3.1b5-hp14s.8) (fork of [JoMei9019-real/AirPort-RTW](https://github.com/JoMei9019-real/AirPort-RTW)) | Dynamic regulatory domain (`rtwcc=ID`), HT40/VHT80 validation, BTM 5 GHz guard, connected hidden-SSID directed scan, TX tuning (`stall=32`, `resume=64`, `queue=2048`), `-rtwnoawdlhop`, BT coex telemetry | [docs/networking.md](docs/networking.md) |
| AirPort_RTW88.kext 2.0.0 *(disabled)* | [AbyanDimas/Realtek-AirPort-Family](https://github.com/AbyanDimas/Realtek-AirPort-Family/releases/tag/v2.0.0-hp14s) (fork of [xnoah222/Realtek-AirPort-Family](https://github.com/xnoah222/Realtek-AirPort-Family)) | Kept disabled in `config.plist` for 1-toggle rollback | [docs/networking.md](docs/networking.md) |
| TGLDmic.kext 0.5.6 (`v0.5.6-hp14s`) | [AbyanDimas/TGLDmic-Enhanced](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.6-hp14s) (fork of [rodrigosalesf/TGLDmic-Enhanced](https://github.com/rodrigosalesf/TGLDmic-Enhanced)) | HP `103c:8a1f` support, S0ix/CRST recovery, `00:16.0` HECI/CSME check, ROM_ERROR decode, retry backoff, and S5 shutdown cleanup (`-tgldmicadlsvc`) | [docs/audio-mic.md](docs/audio-mic.md) |
| HP14SAudioTapFix.kext 1.0.0 | [Post-Install/HP14SAudioTapFix](Post-Install/HP14SAudioTapFix/README.md) (`local.hp14s.HP14SAudioTapFix`) | Keeps AppleHDA virtual tap stream aligned to 48 kHz to avoid VoiceProcessorV3 call overload | [docs/audio-mic.md](docs/audio-mic.md) |
| HPCamFix.kext 1.2.2 (`v1.2.2`) | [AbyanDimas/HPCamFix](https://github.com/AbyanDimas/HPCamFix/releases/tag/v1.2.2) (`com.hp14s.HPCamFix`) | Restores `HS03` camera port + APFS `PageGuard 1.2.2-apfs1` for `CMIOBaseUnits` & `AVFCapture` | [docs/input-usb-battery.md](docs/input-usb-battery.md) |
| BlueToolFixup.kext 2.7.3 (`v2.7.3-apfs1`) | [AbyanDimas/BrcmPatchRAM](https://github.com/AbyanDimas/BrcmPatchRAM/releases/tag/v2.7.3-apfs1) (fork of [acidanthera/BrcmPatchRAM](https://github.com/acidanthera/BrcmPatchRAM)) | APFS compressed-page `PageGuard` preventing `bluetoothd`/`BlueTool` `decmpfs error 94` / `SIGBUS` crash loops (`-btlfxnoevict`, `-btlfxnorevalidate`) | [docs/networking.md](docs/networking.md) |
| RealtekBluetoothFirmware 1.0.0 + RealtekBTPatcher 1.1.0 | [AbyanDimas/RealtekBluetoothFirmware](https://github.com/AbyanDimas/RealtekBluetoothFirmware/releases/tag/v1.1.0-hp14s) (fork of [Nguyen12345tt/RealtekBluetoothFirmware](https://github.com/Nguyen12345tt/RealtekBluetoothFirmware)) | Valid `0xEB` static random address, BT 5.0 `0x0A` reset gate, 288B stack buffer, `rtbtidle` clamp, live IORegistry telemetry | [docs/networking.md](docs/networking.md) |
| SMCBatteryManager 1.3.9 + SMCProcessor 1.3.9 | [AbyanDimas/VirtualSMC](https://github.com/AbyanDimas/VirtualSMC/releases/tag/v1.3.9-hp14s) (fork of [acidanthera/VirtualSMC](https://github.com/acidanthera/VirtualSMC)) | Battery EC-glitch debounce/AC fallback + `SMCProcessor` RAPL race flicker & 32-bit wraparound fix | [docs/input-usb-battery.md](docs/input-usb-battery.md) |
| HP14SSMC.kext 1.1.3 (`v1.1.3`) | [AbyanDimas/HP14SSMC](https://github.com/AbyanDimas/HP14SSMC/releases/tag/v1.1.3) | EC fan metadata (`F0ID/F0Md/F0Mn/F0Mx/F0Tg`), `TA0P` (`TZ01._TMP`), `TS0P` (`SEN1._TMP`), 2-sample debounce, read-only HP WMI telemetry, optional `SSDT-HP14S-THRM.aml` | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| AppleALC.kext 1.9.9 | [AbyanDimas/AppleALC](https://github.com/AbyanDimas/AppleALC) (fork of [acidanthera/AppleALC](https://github.com/acidanthera/AppleALC)) | Added Realtek ALC236 `layout-id 98` for HP 14s-dq5xxx (`103c:8a1f`) | [docs/audio-mic.md](docs/audio-mic.md) |
| S0ixStandby.kext 0.10.22 (`v0.10.22-hp14s.1`) | [AbyanDimas/S0ixStandby](https://github.com/AbyanDimas/S0ixStandby/releases/tag/v0.10.22-hp14s.1) (fork of [labrouss/S0ixStandby](https://github.com/labrouss/S0ixStandby)) | Ported `-s0ixrtwpm`, `-s0ixd3sleep`, and read-only `RTL8822CE L1SS` diagnostics on top of upstream `v0.10.22` | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| DeepIdleInputWake.kext 1.1.1 | Upstream release (unmodified) | Keyboard IRQ 1 and trackpad GPIO pin 6 wake routing | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| WhateverXe-Graphics | 0.4.6 (upgraded from 0.4.4) | Required /Library/Extensions and /Library/GPUBundles payload | [Post-Install/README.md](Post-Install/README.md) |
| VoltageShift | v1.25 / 1.24 | LaunchDaemon capping PL1/PL2 (20W/30W AC, 12W/18W LPM) | [Post-Install/README.md](Post-Install/README.md) |
| RealtekRTL8822CMenu | 0.0.6 | Legacy tray helper, only needed if switching back to disabled RealtekRTL8822C.kext | [Post-Install/README.md](Post-Install/README.md) |

## OpenCore ACPI & Kexts

<details>
<summary><b>ACPI Tables (11 enabled)</b></summary>

* `SSDT-EC.aml` (Fake ACID0001 EC)
* `SSDT-USBX.aml` (USB power properties)
* `SSDT-PLUG-ALT.aml` (XCPM plugin-type=1)
* `SSDT-RTCAWAC.aml` (AWAC/RTC STAS=1)
* `SSDT-PNLF.aml` (Internal panel backlight)
* `SSDT-XOSI.aml` (Windows OSI emulation for I2C HID)
* `SSDT-SBUS-MCHC.aml` (MCHC and SBUS.BUS0)
* `SSDT-GPI0.aml` (Enables GPI0 for native interrupt touchpad)
* `SSDT-DEEPIDLE.aml` (Deep Idle LPS0 / GPE LXEN)
* `SSDT-BAT0.aml` (Battery _BIX/_BST cleanup with HT03XL / L11119-855 telemetry)
* `SSDT-HP14S-THRM.aml` (Optional HP WMI thermal profile setter for HP14SSMC)

</details>

<details>
<summary><b>Kernel Extensions (49 entries in config.plist)</b></summary>

* Core: Lilu 1.7.3 (`16 KiB`), DebugEnhancer 1.1.1 (disabled), AMFIAnchor 0.1.2, AMFIAnchorInjector 1.0.0, VP9SigningAnchor 1.0.0, RestrictEvents 1.1.6, HPCamFix 1.2.2 (`PageGuard`)
* Graphics & DRM: WhateverXe 0.9.2-hp14s.2 (`-wex-d13-dither`), XeAV1 1.0.5, XeVPx 1.2.2, XeDRMFix 1.1.2 (`PageGuard`)
* SMC / CPU / Storage / Battery: VirtualSMC 1.3.8, SMCProcessor 1.3.9 (`HP14SRaplFix`), SMCSuperIO 1.3.8, ECEnabler 1.0.6, SMCBatteryManager 1.3.9, HP14SSMC 1.1.3, CpuTscSync 1.1.2, CpuTopologyRebuild 2.0.2, NVMeFix 1.1.3
* Audio: AppleALC 1.9.9, HP14SAudioTapFix 1.0.0, TGLDmic 0.5.6
* Input / Keys: VoodooPS2Controller 2.3.7 (`ps2kbdonly=1`), VoodooI2C 2.9.1 (+ Services, VoodooGPIO 1.2, VoodooInput), VoodooI2CHID 1, BrightnessKeys 1.0.3
* Networking / USB / Card Reader: IOSkywalkFamily 1.0, IO80211FamilyLegacy 1200.12.2b1, AirPortRTW 1.3.1b5-hp14s.8, AirPort_RTW88 2.0.0 (disabled rollback), RealtekRTL8822C 0.0.6 (disabled), BlueToolFixup 2.7.3-apfs1 (`PageGuard`), RealtekBluetoothFirmware 1.0.0, RealtekBTPatcher 1.1.0, USBMap 1.0, HoRNDIS 9.2, RealtekCardReader 0.9.8, RealtekCardReaderFriend 1.0.5
* Sleep: HibernationFixup 1.5.4, S0ixStandby 0.10.22-hp14s.1, DeepIdleInputWake 1.1.1

</details>

## Credits

* [Acidanthera](https://github.com/acidanthera) (OpenCorePkg, Lilu, VirtualSMC, AppleALC, RestrictEvents, NVMeFix, BrcmPatchRAM, HibernationFixup, BrightnessKeys, VoodooPS2, CpuTscSync)
* [b00t0x](https://github.com/b00t0x/WhateverXe) and contributors (coolchenK, #62, #163, #235, #267, #299)
* [JoMei9019-real](https://github.com/JoMei9019-real/AirPort-RTW) (AirPortRTW)
* [xnoah222](https://github.com/xnoah222/Realtek-AirPort-Family)
* [Nguyen12345tt](https://github.com/Nguyen12345tt/RealtekBluetoothFirmware) (RealtekBluetoothFirmware & RealtekBTPatcher)
* [rodrigosalesf](https://github.com/rodrigosalesf/TGLDmic-Enhanced)
* [labrouss](https://github.com/labrouss/S0ixStandby) & agostino64 (DeepIdleInputWake)
* [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C), [1Revenger1](https://github.com/1Revenger1/ECEnabler), [corpnewt](https://github.com/corpnewt), [Dortania](https://dortania.github.io/), [gajjartejas](https://github.com/gajjartejas/Lenovo-Ideapad-3-15IML05-Hackintosh)
