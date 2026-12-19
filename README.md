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
| iGPU | Intel UHD Graphics (8086:46b3, rev 0x0c, 64 EU) | Working | WhateverXe 0.9.2 + WhateverXe-Graphics-0.4.6.pkg (Metal 2, 1536 MB) |
| VideoToolbox | H.264 encode/decode, HEVC, VP9, VP8 & AV1 decode | Working | TGLCodechalPitchFix + TGLContextTeardownBarrier; VP9 (`'vp09'`) & VP8 (`'vp08'`) HW decode via [XeVPx](https://github.com/AbyanDimas/XeVPx) (`XeVPx.kext` + `XeVPx-v1.2.0-macOS.pkg`); AV1 (`'av01'`) HW decode via [XeAV1](https://github.com/AbyanDimas/XeAV1) (`XeAV1.kext` + `XeAV1-v1.0.3-macOS.pkg`) |
| External HDMI | HDMI video output | Working | Glitch-free hotplug/modeset via WhateverXe 0.9.0 Display13 DBuf/WM/MBUS & 8bpc HDMI EDID patches (HDMI audio WIP/paused: [draft](docs/drafts/hdmi-audio.md)) |
| NVMe | SK hynix BC901 256 GB (1c5c:1d59, x4 8.0 GT/s) | Working | NVMeFix 1.1.3 (TRIM enabled) |
| Wi-Fi | Realtek RTL8822CE PCIe (10ec:c822) | Working | Patched AirPort_RTW88 2.0.0 + IOSkywalkFamily block + IO80211FamilyLegacy |
| Bluetooth | Realtek USB Radio (0bda:b00c) | Working | RealtekBluetoothFirmware 1.0.0 + custom BlueToolFixup 2.7.2 (clamps SCO/HFP drain-voice underflow for TWS mic) |
| Audio | Realtek ALC236 (0x10EC0236 / 103c:8a1f) | Working | AppleALC 1.9.9 (layout-id 98) |
| Internal Mic | 2ch Intel DSP DMIC (NHLT) | Working | Custom TGLDmic-Enhanced (0.5.4, -tgldmicadlsvc) |
| Touchpad | Synaptics SYNA32C5 (06CB:CD50, I2C) | Working | VoodooI2C 2.9.1 + VoodooI2CHID + VoodooGPIO (GPIO interrupt pin 6) |
| Keyboard & Brightness | PS/2 + brightness keys (F2/F3) | Working | VoodooPS2Controller 2.3.7 + BrightnessKeys 1.0.3 + GFX0.DD1F -> DD02 rename |
| Camera | HP TrueVision HD Camera (0408:536c) | Working | Mapped on HS03 (USBMap 1.0) + HPCamFix 1.2.1 (eliminates boot race; native Sonoma `Portrait`/`Studio Light`/`Reactions` blocked by ANE-only `CVM-H13/14/15` `.hwx`) |
| USB & Card Reader | 2x USB-A + 1x USB-C + SD slot | Partial | Trimmed USBMap 1.0 (HS01-HS04, HS10, SS01-SS04); RealtekCardReader 0.9.8 + CardReaderFriend 1.0.5 loaded (SD slot & Type-C untested) |
| Battery | HP HT03XL (SMCBatteryManager 1.3.9 + ECEnabler + SSDT-BAT0) | Working | `_Q20 -> XQ20`, `TB0T`, instant AC/charging, EC-glitch debounce, per-cell voltage, Cycle Count, DesignCapacity (3620 mAh), Serial (L11119-855) |
| Sleep / Wake | Modern Standby (S0ix / Deep Idle) | Working | S0ixStandby 0.10.3 (-s0ixd3sleep + -s0ixrtwpm); PC10 reaches 98-99%, Dark Wake Count 0, clean Discord/Wi-Fi wake (SLP_S0 blocked by SPB) |
| Sensors | CPU package temp / power | Partial | SMCProcessor 1.3.8 + SMCSuperIO 1.3.8 enabled; no EC fan RPM sensor |

## Forked / Customized Kexts & Packages

| Component | Source / Fork | Notes | Details |
| :--- | :--- | :--- | :--- |
| WhateverXe.kext 0.9.2 | [AbyanDimas/WhateverXe](https://github.com/AbyanDimas/WhateverXe/releases/tag/v0.9.2-hp14s) (fork of [b00t0x/WhateverXe](https://github.com/b00t0x/WhateverXe)) | Base 0.9.0 + CSB12-intake fix, TGLCodechalPitchFix (#235), TGLContextTeardownBarrier (#62), Display13 S0ix sleep wells (#299), Display13 HDMI DBuf/WM/MBUS (#297) & 8bpc EDID (#268), Wa_14011060649, TGLSemKick (#239), TGLScanlineKick (#320) | [docs/graphics.md](docs/graphics.md) |
| XeAV1.kext 1.0.0 (`v1.0.3`) | [AbyanDimas/XeAV1](https://github.com/AbyanDimas/XeAV1/releases/tag/v1.0.3) | Hardware AV1 (`'av01'`) VideoToolbox decoder (`XeAV1.bundle` + `XeAV1Ldr` via `XeAV1-v1.0.3-macOS.pkg`) & Lilu `Sandbox.kext` GPU bundle admission (`XeAV1Supported = Yes`) | [docs/graphics.md](docs/graphics.md) |
| XeVPx.kext 1.2.0 (`v1.2.0`) | [AbyanDimas/XeVPx](https://github.com/AbyanDimas/XeVPx/releases/tag/v1.2.0) | Standalone hardware VP9 (`'vp09'` via Gen12 HCP) & VP8 (`'vp08'` via Gen12 MFX) VideoToolbox decoder (`XeVPx.bundle` + `XeVPxLdr` via `XeVPx-v1.2.0-macOS.pkg`) & Lilu `Sandbox.kext` GPU bundle admission (`XeVPxSupported = Yes`) | [docs/graphics.md](docs/graphics.md) |
| VP9SigningAnchor.kext 1.0.0 | Custom AMFI anchor config kext (`com.hp14s.VP9SigningAnchor`) | Loads trusted SPKI anchor via AMFIAnchor alongside `b00t0x` for `HP14S VP9 Software Signing` (`XeAV1`, `XeVPx`, and `AppleIntelTGLGraphicsMTLDriver.bundle`) | [docs/graphics.md](docs/graphics.md) |
| AirPort_RTW88.kext 2.0.0 | [AbyanDimas/Realtek-AirPort-Family](https://github.com/AbyanDimas/Realtek-AirPort-Family/releases/tag/v2.0.0-hp14s) (fork of [xnoah222/Realtek-AirPort-Family](https://github.com/xnoah222/Realtek-AirPort-Family)) | Built on matched rtw88-stable source, anti-stuck EBUSY (err 16) scan fix, AP-only EWMA RSSI + kRTW88EventRSSIChanged events, sleep/wake hooks, efuse.btcoex=0 | [docs/networking.md](docs/networking.md) |
| TGLDmic.kext 0.5.4 | [AbyanDimas/TGLDmic-Enhanced](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v1.0.0-hp14s) (fork of [rodrigosalesf/TGLDmic-Enhanced](https://github.com/rodrigosalesf/TGLDmic-Enhanced)) | Added HP 103c:8a1f subsystem check (0x8a1f103c), HAL offset 512 and gain tuning (-tgldmicadlsvc) | [docs/audio-mic.md](docs/audio-mic.md) |
| HPCamFix.kext 1.2.1 | [AbyanDimas/HPCamFix](https://github.com/AbyanDimas/HPCamFix) (`com.hp14s.HPCamFix`) | Restores `HS03` camera port deterministically (`kextList[0].sys = {true, false}`, `OSNumber(1, 8)`, `8086:51ed` fallback) + unlocks camera effect format gates + Metal/Vision patch scripts | [docs/input-usb-battery.md](docs/input-usb-battery.md) |
| BlueToolFixup.kext 2.7.2 | [AbyanDimas/BrcmPatchRAM](https://github.com/AbyanDimas/BrcmPatchRAM) (fork of [acidanthera/BrcmPatchRAM](https://github.com/acidanthera/BrcmPatchRAM)) | Clamps SCO drain-voice `fAudioBytesOutstanding (+0xea)` underflow for TWS headset mic (`CVSD 8000 Hz`) | [docs/networking.md](docs/networking.md) |
| SMCBatteryManager.kext 1.3.9 | [AbyanDimas/VirtualSMC](https://github.com/AbyanDimas/VirtualSMC) (fork of [acidanthera/VirtualSMC](https://github.com/acidanthera/VirtualSMC)) | EC-glitch debounce, AC fallback fix, per-cell voltage, alarm rate-limit, fast SMBus drain | [docs/input-usb-battery.md](docs/input-usb-battery.md) |
| AppleALC.kext 1.9.9 | [AbyanDimas/AppleALC](https://github.com/AbyanDimas/AppleALC) (fork of [acidanthera/AppleALC](https://github.com/acidanthera/AppleALC)) | Added Realtek ALC236 `layout-id 98` for HP 14s-dq5xxx (`103c:8a1f`) | [docs/audio-mic.md](docs/audio-mic.md) |
| S0ixStandby.kext 0.10.3 | [AbyanDimas/S0ixStandby (`hp14s-0.10.3`)](https://github.com/AbyanDimas/S0ixStandby/tree/hp14s-0.10.3) (fork of [labrouss/S0ixStandby](https://github.com/labrouss/S0ixStandby)) | HDA PM, L1.2, ClkPM, EC wake/filter, TPM CRB idle, Wi-Fi PM + RTL8822CE `-s0ixrtwpm`, and `-s0ixd3sleep` patch | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| DeepIdleInputWake.kext 1.1.1 | Upstream release (unmodified) | Keyboard IRQ 1 and trackpad GPIO pin 6 wake routing | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| WhateverXe-Graphics | 0.4.6 (upgraded from 0.4.4) | Required /Library/Extensions and /Library/GPUBundles payload | [Post-Install/README.md](Post-Install/README.md) |
| VoltageShift | v1.25 / 1.24 | LaunchDaemon capping PL1/PL2 (20W/30W AC, 12W/18W LPM) | [Post-Install/README.md](Post-Install/README.md) |
| RealtekRTL8822CMenu | 0.0.6 | Legacy tray helper, only needed if switching back to disabled RealtekRTL8822C.kext | [Post-Install/README.md](Post-Install/README.md) |

## OpenCore ACPI & Kexts

<details>
<summary><b>ACPI Tables (10 enabled)</b></summary>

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

</details>

<details>
<summary><b>Kernel Extensions (36 entries in config.plist)</b></summary>

* Core: Lilu 1.7.2, DebugEnhancer 1.1.1 (disabled), AMFIAnchor 0.1.2, AMFIAnchorInjector 1.0.0, VP9SigningAnchor 1.0.0, RestrictEvents 1.1.6, HPCamFix 1.2.1
* Graphics: WhateverXe 0.9.2 (custom build), XeAV1 1.0.0 (`v1.0.3`), XeVPx 1.2.0 (`v1.2.0`)
* SMC / CPU / Storage / Battery: VirtualSMC 1.3.8, SMCProcessor 1.3.8, SMCSuperIO 1.3.8, ECEnabler 1.0.6, SMCBatteryManager 1.3.9 (custom build), CpuTscSync 1.1.2, CpuTopologyRebuild 2.0.2, NVMeFix 1.1.3
* Audio: AppleALC 1.9.9, TGLDmic 0.5.4 (custom build)
* Input / Keys: VoodooPS2Controller 2.3.7 (keyboard only), VoodooI2C 2.9.1 (+ Services, VoodooGPIO 1.2, VoodooInput), VoodooI2CHID 1, BrightnessKeys 1.0.3
* Networking / USB / Card Reader: IOSkywalkFamily 1.0, IO80211FamilyLegacy 1200.12.2b1, AirPort_RTW88 2.0.0 (custom build), RealtekRTL8822C 0.0.6 (disabled), BlueToolFixup 2.7.2 (custom build), RealtekBluetoothFirmware 1.0.0, USBMap 1.0, HoRNDIS 9.2, RealtekCardReader 0.9.8, RealtekCardReaderFriend 1.0.5
* Sleep: HibernationFixup 1.5.4, S0ixStandby 0.10.3 (custom build), DeepIdleInputWake 1.1.1

</details>

## Credits

* [Acidanthera](https://github.com/acidanthera) (OpenCorePkg, Lilu, VirtualSMC, AppleALC, RestrictEvents, NVMeFix, BrcmPatchRAM, HibernationFixup, BrightnessKeys, VoodooPS2, CpuTscSync)
* [b00t0x](https://github.com/b00t0x/WhateverXe) and contributors (coolchenK, #62, #163, #235, #267, #299)
* [xnoah222](https://github.com/xnoah222/Realtek-AirPort-Family)
* [rodrigosalesf](https://github.com/rodrigosalesf/TGLDmic-Enhanced)
* [labrouss](https://github.com/labrouss/S0ixStandby) & agostino64 (DeepIdleInputWake)
* [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C), [1Revenger1](https://github.com/1Revenger1/ECEnabler), [corpnewt](https://github.com/corpnewt), [Dortania](https://dortania.github.io/), [gajjartejas](https://github.com/gajjartejas/Lenovo-Ideapad-3-15IML05-Hackintosh)
