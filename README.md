# HP-14s-dq5xxx-Hackintosh

Personal OpenCore `1.0.8` EFI & engineering documentation for **HP Laptop 14s-dq5xxx** (`Board 8A1F`, Core `i3-1215U`, Intel UHD Graphics `8086:46b3`, Realtek `RTL8822CE`) running **macOS Sonoma `14.8.9` (`23J631`)**.

> [!WARNING]
> **DISCLAIMER / NO SUPPORT:**
> This is a **personal hobby & engineering archive**. Community issues/PRs are **not accepted**, this EFI is **not recommended for general installation**, and the author takes **no responsibility or liability for any hardware, firmware, or data damage** resulting from using anything in this repository.
> All `SMBIOS` identifiers (`SystemSerialNumber`, `MLB`, `SystemUUID`, `ROM`) have been wiped from every `config.plist` and release archive.

---

## Proof of Concept — macOS Sonoma 14.8.9 (`23J631`)

| macOS Sonoma 14.8.9 (`23J631`) |
| :---: |
| ![macOS Sonoma 14.8.9 on HP 14s-dq5xxx](14.x/14.8.9/screenshot.png) |

---

## Navigation

- **OpenCore Walkthrough:** [INSTALLATION_GUIDE_OPENCORE.md](INSTALLATION_GUIDE_OPENCORE.md)
- **Post-Install Packages & Scripts:** [Post-Install/README.md](Post-Install/README.md)
- **Raw Linux / ACPI Dumps:** [`ACPI-Linux-Dumps/`](ACPI-Linux-Dumps) (`dsdt.dat`, `nhlt.dat`, `lspci.txt`, `sof-dmesg.txt`, `bt-usb.txt`, `.aml` tables)
- **Technical Deep-Dives (`docs/`):**
  - [Networking & Bluetooth (`AirPort_RTW88 2.0.0`, `RTL8822CE`)](docs/networking.md)
  - [Graphics, VideoToolbox & Metal (`WhateverXe 0.8.7` patches)](docs/graphics.md)
  - [Audio & Internal Mic (`AppleALC ALC236` + `TGLDmic`)](docs/audio-mic.md)
  - [Sleep, Deep Idle (`S0ixStandby`) & Thermal (`VoltageShift`)](docs/sleep-power-thermal.md)
  - [Input (`SYNA32C5` GPIO), USBMap, Battery & Sensors](docs/input-usb-battery.md)
  - [Next Improvements & Known Gaps](docs/roadmap.md)

---

## Hardware & Compatibility Matrix

| Component | Spec | Status | Driver / Kext / Notes |
| :--- | :--- | :--- | :--- |
| **Model / Board** | HP Laptop 14s-dq5xxx (`8A1F`, BIOS `F.22`) | Working | SMBIOS `MacBookPro16,2` (OpenCore `1.0.8`) |
| **CPU** | Intel Core `i3-1215U` (2P + 4E, `906A4`) | Working | `Cpuid1Data`/`Mask` + `CpuTopologyRebuild 2.0.2` + `CpuTscSync 1.1.2` + `SSDT-PLUG-ALT` |
| **Memory** | `16 GB` DDR4-3200 Dual-Channel (SK Hynix + Nanya) | Working | Native recognition |
| **iGPU** | Intel UHD Graphics (`8086:46b3`, rev `0x0c`, 64 EU) | Working | Custom `WhateverXe 0.8.7` + `WhateverXe-Graphics-0.4.6.pkg` (`Metal 2`, `1536 MB`) |
| **VideoToolbox** | Hardware H.264 encode/decode & HEVC decode | Working | `TGLCodechalPitchFix` + `TGLContextTeardownBarrier` (`AV1`/`VP9` CPU fallback) |
| **HDMI Output** | External HDMI display port | Broken | Severe display glitch on hotplug; not usable |
| **Storage (NVMe)** | SK hynix BC901 `256 GB` (`1c5c:1d59`, x4 `8.0 GT/s`) | Working | `NVMeFix 1.1.3` (TRIM enabled) |
| **Wi-Fi** | Realtek `RTL8822CE` PCIe (`10ec:c822`) | Working | Custom `AirPort_RTW88 2.0.0` + `IOSkywalkFamily` block + `IO80211FamilyLegacy` |
| **Bluetooth** | Realtek USB Radio (`0bda:b00c`) | Partial / Unreliable | `RealtekBluetoothFirmware 1.0.0` + `BlueToolFixup 2.7.2` (firmware loads; RF pairing limited) |
| **Audio (Analog)** | Realtek `ALC236` (`0x10EC0236` / `103c:8a1f`) | Working | `AppleALC 1.9.8` (`layout-id = 13`) |
| **Internal Mic (DMIC)** | 2ch Intel DSP DMIC (`NHLT`) | Working | `TGLDmic 0.5.2` (`-tgldmicadlsvc`) |
| **Touchpad** | Synaptics `SYNA32C5` (`06CB:CD50`, I2C) | Working | `VoodooI2C 2.9.1` + `VoodooI2CHID` + `VoodooGPIO` (Native GPIO Interrupt `pin 6`) |
| **Keyboard & Brightness** | PS/2 Keyboard + Brightness Keys (`F2`/`F3`) | Working | `VoodooPS2Controller 2.3.7` + `BrightnessKeys 1.0.3` + `GFX0.DD1F -> DD02` rename |
| **Camera** | HP TrueVision HD Camera (`0408:536c`) | Working | Mapped on `HS03` (`USBMap 1.0`) |
| **USB Ports** | 2x USB-A + 1x USB-C | Working | `USBMap 1.0` (`HS05`–`HS09` stubs pending trim; SD card reader unmapped) |
| **Battery** | HP Primary (`SMCBatteryManager 1.3.8` + `ECEnabler 1.0.6`) | Partial | % / Cycle Count work; Serial shows `"SerialNumber"`, current telemetry partial |
| **Sleep / Wake (`S0ix`)** | Modern Standby / Deep Idle | Partial | Fast lid close/open wake (`0.61s`–`0.68s`, `-s0ixecwake`); `PC10 / SLP_S0 = 0` (`-nodisplaysleepDC6`) |
| **Sensors** | CPU package temperature / power | Partial | `SMCProcessor 1.3.8`; no EC fan RPM sensor |

---

## Forked / Customized Kexts & Installed Packages

| Component | Version / ID | Key Customizations / Role | Details |
| :--- | :--- | :--- | :--- |
| **`WhateverXe.kext`** | `0.8.7` (`2c932530...`, fork of `b00t0x/WhateverXe`) | `CSB12-intake` no-op fix, `TGLCodechalPitchFix` (`#235`), `TGLContextTeardownBarrier` (`#62`), `WEXDisplay13SleepWellsReady` (`coolchenK` / `#299`), `-wex-noccs` (`#163`/`#267`) | [docs/graphics.md](docs/graphics.md) |
| **`AirPort_RTW88.kext`** | `2.0.0` (`0c3a49e0...`, fork of `xnoah222/Realtek-Airport-Family`) | Matched `xnoah222` `rtw88-stable` base (`1.6M`), `quiesceForSystemSleep`/`restoreAfterSystemWake`, anti-stuck `EBUSY (16)` scan fix, AP-only EWMA RSSI + `kRTW88EventRSSIChanged`, `efuse.btcoex = 0` | [docs/networking.md](docs/networking.md) |
| **`TGLDmic.kext`** | `0.5.2` | Internal Alder Lake DMIC capture via `-tgldmicadlsvc` | [docs/audio-mic.md](docs/audio-mic.md) |
| **`S0ixStandby.kext`** | `0.9.2` | HDA PM, L1.2, ClkPM, EC wake (`-s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -s0ixecwake`) | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| **`DeepIdleInputWake.kext`** | `1.1.1` | Keyboard (`IRQ 1`) + Trackpad (`TPD0 pin 6 / IRQ 14`) wake routing | [docs/sleep-power-thermal.md](docs/sleep-power-thermal.md) |
| **`WhateverXe-Graphics`** | `0.4.6` (upgraded from `0.4.4`) | Required `/Library/Extensions` & `/Library/GPUBundles` runtime | [Post-Install/README.md](Post-Install/README.md) |
| **`VoltageShift`** | `v1.25` / `1.24` | LaunchDaemon (`PL1=20W / PL2=30W` AC, `12W / 18W` LPM) mitigating `400 MHz` drops | [Post-Install/README.md](Post-Install/README.md) |
| **`RealtekRTL8822CMenu`** | `0.0.6` | Legacy Wi-Fi tray helper (only needed if using disabled `RealtekRTL8822C.kext`) | [Post-Install/README.md](Post-Install/README.md) |

---

## OpenCore Kexts & ACPI Overview

<details>
<summary><b>ACPI Tables (9 Enabled)</b></summary>

| File | Description | Link |
| :--- | :--- | :--- |
| `SSDT-EC.aml` | Fake Embedded Controller (`ACID0001`) | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-USBX.aml` | USB power supply & wake limits | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-PLUG-ALT.aml` | `plugin-type=1` CPU power management (`XCPM`) | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-RTCAWAC.aml` | AWAC/RTC compatibility (`STAS=1`) | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-PNLF.aml` | Internal display backlight device | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-XOSI.aml` | `_OSI` -> `XOSI` Windows emulation for I2C HID | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-SBUS-MCHC.aml` | Missing `MCHC` + `SBUS.BUS0` devices | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-GPI0.aml` | Enables `GPI0` (`GPHD=0`) for native interrupt touchpad | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |
| `SSDT-DEEPIDLE.aml` | Enables `LPS0` / `_GPE` `LXEN` Deep Idle | [ACPI-Tables](ACPI-Linux-Dumps/ACPI-Tables) |

</details>

<details>
<summary><b>Kernel Extensions (30 Entries in `config.plist`)</b></summary>

- **Core / Patching:** `Lilu` `1.7.2`, `DebugEnhancer` `1.1.1` *(Disabled)*, `AMFIAnchor` `0.1.2`, `AMFIAnchorInjector` `1.0.0`, `RestrictEvents` `1.1.6`
- **Graphics:** `WhateverXe` `0.8.7` *(custom build)*
- **SMC / CPU / NVMe / Battery:** `VirtualSMC` `1.3.8`, `SMCProcessor` `1.3.8`, `SMCBatteryManager` `1.3.8`, `ECEnabler` `1.0.6`, `CpuTscSync` `1.1.2`, `CpuTopologyRebuild` `2.0.2`, `NVMeFix` `1.1.3`
- **Audio:** `AppleALC` `1.9.8`, `TGLDmic` `0.5.2`
- **Input / Keys:** `VoodooPS2Controller` `2.3.7` (`VoodooPS2Keyboard` only), `VoodooI2C` `2.9.1` (+ `VoodooI2CServices`, `VoodooGPIO` `1.2`, `VoodooInput`), `VoodooI2CHID` `1`, `BrightnessKeys` `1.0.3`
- **Networking / BT / USB:** `IOSkywalkFamily` `1.0`, `IO80211FamilyLegacy` `1200.12.2b1`, `AirPort_RTW88` `2.0.0` *(custom build)*, `RealtekRTL8822C` `0.0.6` *(Disabled)*, `BlueToolFixup` `2.7.2`, `RealtekBluetoothFirmware` `1.0.0`, `USBMap` `1.0`, `HoRNDIS` `9.2`
- **Sleep / Wake:** `HibernationFixup` `1.5.4`, `S0ixStandby` `0.9.2`, `DeepIdleInputWake` `1.1.1`

</details>

---

## Credits

- [Acidanthera](https://github.com/acidanthera) for OpenCorePkg, Lilu, VirtualSMC, AppleALC, RestrictEvents, NVMeFix, BrcmPatchRAM (`BlueToolFixup`), HibernationFixup, BrightnessKeys, VoodooPS2, CpuTscSync
- [b00t0x](https://github.com/b00t0x/WhateverXe) and contributors (`coolchenK`, `#62`, `#163`, `#235`, `#267`, `#299`) for Alder Lake graphics bring-up (`WhateverXe`)
- [xnoah222](https://github.com/xnoah222/Realtek-Airport-Family) for `AirPort_RTW88`
- `labrouss` (`TGLDmic`, `S0ixStandby`) & `agostino64` (`DeepIdleInputWake`)
- [VoodooI2C](https://github.com/VoodooI2C/VoodooI2C), [1Revenger1](https://github.com/1Revenger1/ECEnabler), [b00t0x/CpuTopologyRebuild](https://github.com/b00t0x/CpuTopologyRebuild), [corpnewt](https://github.com/corpnewt), [Dortania](https://dortania.github.io/), and [gajjartejas](https://github.com/gajjartejas/Lenovo-Ideapad-3-15IML05-Hackintosh) for repo documentation structure inspiration.
