# OpenCore Configuration Notes (HP 14s-dq5xxx)

OpenCore 1.0.8 setup for HP Laptop 14s-dq5xxx (Board 8A1F, BIOS F.22, Intel Core i3-1215U) running macOS Sonoma 14.8.9 (23J631). Every value below matches [EFI/OC/config.plist](EFI/OC/config.plist) on branch dev.

> [!CAUTION]
> Personal archive only. PlatformInfo serial fields (SystemSerialNumber, MLB, SystemUUID, and ROM) are cleared in config.plist and release archives. Generate your own MacBookPro16,2 SMBIOS locally before booting.

## Platform

- OpenCore: 1.0.8 (RELEASE)
- SMBIOS: MacBookPro16,2 (UpdateSMBIOSMode = Custom, Automatic = True)
- CPU: Intel Core i3-1215U (Alder Lake-U, 2P + 4E, CPUID 906A4, CFG Lock enabled)
- iGPU: Intel UHD Graphics 8086:46b3 (rev 0x0c, 64 EU)
- RAM: 16 GB DDR4-3200
- Storage: SK hynix BC901 256 GB NVMe (1c5c:1d59)
- Wi-Fi / BT: Realtek RTL8822CE PCIe (10ec:c822) + USB BT (0bda:b00c on HS10)
- Audio / Mic: Realtek ALC236 (8086:51c8, layout-id 98) + 2ch Intel DSP DMIC (NHLT)
- Camera / Input: HP TrueVision HD Camera (0408:536c on HS03), PS/2 keyboard (HPQ8001), Synaptics SYNA32C5 I2C touchpad (06CB:CD50, GPIO pin 6)

## BIOS Settings (F.22)

- Disable Secure Boot and Fast Boot
- Enable Virtualization Technology (VTx), UEFI Boot, and USB Boot
- VT-d and CFG Lock remain locked in BIOS F.22 and are handled by OpenCore (DisableIoMapper and AppleXcpmCfgLock)

## ACPI

### ACPI -> Add (11 enabled)

| Table | Purpose |
| :--- | :--- |
| SSDT-EC.aml | Fake ACID0001 Embedded Controller under _SB.PC00.LPCB (laptop) |
| SSDT-USBX.aml | Generic USBX device for USB power properties |
| SSDT-PLUG-ALT.aml | Redefines modern CPU devices as Processor objects and sets plugin-type=1 for XCPM |
| SSDT-RTCAWAC.aml | AWAC/legacy RTC compatibility fix (STAS=1) |
| SSDT-PNLF.aml | PNLF device (_UID 19) for internal eDP backlight; paired with PNLF to XNLF rename |
| SSDT-XOSI.aml | Windows OSI override (through Windows 10 v1809) for I2C HID attachment; paired with _OSI to XOSI rename |
| SSDT-SBUS-MCHC.aml | Defines MCHC and SBUS.BUS0 devices for SMBus compatibility |
| SSDT-GPI0.aml | Sets GPHD=0 in _SB.GPI0._INI (INTC1055) for native SYNA32C5 GPIO interrupt routing |
| SSDT-DEEPIDLE.aml | LPS0 / _GPE LXEN hooks for S0ix Deep Idle (S0ixStandby) |
| SSDT-BAT0.aml | HT03XL battery _BIX/_BST cleanup (serial L11119-855, DesignCapacity, temperature, current, mAh accuracy) |
| SSDT-HP14S-THRM.aml | Optional HP WMI thermal profile setter (\_SB.WMID.STPM) for HP14SSMC |

### ACPI -> Delete

Two disabled stock template entries (Delete CpuPm, Delete Cpu0Ist; Enabled = False).

### ACPI -> Patch (6 enabled)

| Comment | Table | Count | Find | Replace |
| :--- | :--- | :--- | :--- | :--- |
| PNLF to XNLF Rename | any | 0 | 504e4c46 | 584e4c46 |
| _OSI to XOSI rename (for SSDT-XOSI.aml) | any | 0 | 5f4f5349 | 584f5349 |
| Brightness keys: Notify GFX0.DD1F -> DD02 | DSDT | 2 | 865e5e5e2e4746583044443146 | 865e5e5e2e4746583044443032 |
| BAT0 _BIX to XBIX rename (for SSDT-BAT0.aml) | DSDT | 1 | 5f42495800 | 5842495800 |
| BAT0 _BST to XBST rename (for SSDT-BAT0.aml) | DSDT | 1 | 5f42535400 | 5842535400 |
| EC0 _Q20 to XQ20 rename (for SSDT-BAT0.aml PNOT & notify fix) | DSDT | 1 | 5f51323000 | 5851323000 |

### ACPI -> Quirks

- ResetLogoStatus = True (all other ACPI quirks False).

## Booter

### Booter -> MmioWhitelist (3 enabled)

| Address | Comment |
| :--- | :--- |
| 0xc0000000 | PCIe ECAM 0xC0000000 |
| 0xfe000000 | PCH MMIO 0xFE000000 |
| 0xff000000 | BIOS Flash 0xFF000000 |

### Booter -> Patch

- 1 disabled entry (macOS to hacOS, Count = 1, Enabled = False).

### Booter -> Quirks

- Enabled (True): AvoidRuntimeDefrag, DevirtualiseMmio, EnableSafeModeSlide, FixupAppleEfiImages, ProtectUefiServices, ProvideCustomSlide, RebuildAppleMemoryMap, SyncRuntimePermissions
- ResizeAppleGpuBars = -1

## DeviceProperties -> Add

Functional entries:

- PciRoot(0x0)/Pci(0x2,0x0) (Intel UHD Graphics, Alder Lake-U 64 EU):
  - framebuffer-patch-enable = 01000000
  - framebuffer-stolenmem = 0000c003 (64 MB)
- PciRoot(0x0)/Pci(0x1f,0x3) (Intel Alder Lake PCH-P HD Audio / Realtek ALC236):
  - layout-id = 62000000 (98 decimal)
- PciRoot(0x0)/Pci(0x1f,0x0) (Intel Alder Lake PCH eSPI Controller, generic EC fan config for SMCSuperIO):
  - ec-device = generic
  - fan-count = 01000000
  - fan0-addr = b0000000
  - fan0-big = 00000000
  - fan0-div = 01000000
  - fan0-dividend = 00000000
  - fan0-inverse = 00000000
  - fan0-mul = 01000000
  - fan0-size = 02000000

Cosmetic labels (AAPL,slot-name, device_type, model only):
- PciRoot(0x0)/Pci(0x0,0x0) Host bridge
- PciRoot(0x0)/Pci(0x4,0x0) Intel Alder Lake Dynamic Tuning Processor Participant
- PciRoot(0x0)/Pci(0x8,0x0) Intel Gaussian & Neural Accelerator
- PciRoot(0x0)/Pci(0x14,0x2) PCH Shared SRAM
- PciRoot(0x0)/Pci(0x15,0x0) Serial IO I2C Controller #0
- PciRoot(0x0)/Pci(0x15,0x1) Serial IO I2C Controller #1 (Trackpad)
- PciRoot(0x0)/Pci(0x16,0x0) PCH HECI Controller
- PciRoot(0x0)/Pci(0x1c,0x0)/Pci(0x0,0x0) Realtek RTL8822CE
- PciRoot(0x0)/Pci(0x1d,0x0)/Pci(0x0,0x0) SK hynix BC901 NVMe
- PciRoot(0x0)/Pci(0x1f,0x4) PCH-P SMBus Host Controller
- PciRoot(0x0)/Pci(0x1f,0x5) PCH SPI Controller

## Kernel

### Kernel -> Add (49 entries in load order)

Versions below are CFBundleShortVersionString from each kext Info.plist on disk (IO80211FamilyLegacy also carries CFBundleVersion 1200.12.2b1).

| # | Enabled | BundlePath | Ver | MinKernel | Notes |
| :--- | :--- | :--- | :--- | :--- | :--- |
| 00 | True | Lilu.kext | 1.7.3 | - | 16 KiB trampoline fork (v1.7.3-hp14s.16k); must load first |
| 01 | False | DebugEnhancer.kext | 1.1.1 | - | Disabled for daily boots; enable only when capturing debug logs |
| 02 | True | AMFIAnchor.kext | 0.1.2 | 20.0.0 (max 25.99.99) | Must precede anchor config kexts |
| 03 | True | AMFIAnchorInjector.kext | 1.0.0 | 20.0.0 (max 25.99.99) | Loads b00t0x anchor |
| 04 | True | VP9SigningAnchor.kext | 1.0.0 | 20.0.0 (max 25.99.99) | Loads hp14s-vp9 anchor (XeAV1, XeVPx, MTLDriver) |
| 05 | True | WhateverXe.kext | 0.9.2 | - | v0.9.2-hp14s.2 (TGLHangFix, Display13 dither/sleep wells) |
| 06 | True | XeAV1.kext | 1.0.5 | - | Hardware AV1 VideoToolbox companion |
| 07 | True | XeVPx.kext | 1.2.2 | - | Hardware VP9/VP8 VideoToolbox companion |
| 08 | True | HPCamFix.kext | 1.2.2 | - | Restores HS03 camera port + APFS PageGuard |
| 09 | True | XeDRMFix.kext | 1.1.2 | 20.0.0 | AppleGVA/SkyLight DRM patch + APFS PageGuard |
| 10 | True | VirtualSMC.kext | 1.3.8 | - | SMC emulator |
| 11 | True | SMCProcessor.kext | 1.3.9 | - | Fork with HP14SRaplFix |
| 12 | True | SMCSuperIO.kext | 1.3.8 | - | EC fan tachometer sensor (generic EC 0xB0) |
| 13 | True | ECEnabler.kext | 1.0.6 | - | Multi-byte EC field reads |
| 14 | True | SMCBatteryManager.kext | 1.3.9 | - | Fork with EC-glitch debounce and AC fallback |
| 15 | True | HP14SSMC.kext | 1.1.3 | - | Fan metadata, TA0P/TS0P temps, read-only HP WMI keys |
| 16 | True | CpuTscSync.kext | 1.1.2 | - | TSC sync across cores |
| 17 | True | CpuTopologyRebuild.kext | 2.0.2 | - | Exposes P/E cores as 8 logical CPUs |
| 18 | True | RestrictEvents.kext | 1.1.6 | - | Memory/CPU/update compatibility |
| 19 | True | NVMeFix.kext | 1.1.3 | - | NVMe power management |
| 20 | True | AppleALC.kext | 1.9.9 | - | Fork with ALC236 layout-id 98 |
| 21 | True | HP14SAudioTapFix.kext | 1.0.0 | 23.0.0 | Keeps AppleHDA virtual tap stream at 48 kHz; loads after AppleALC |
| 22 | True | VoodooPS2Controller.kext | 2.3.7 | - | PS/2 controller |
| 23 | True | VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Keyboard.kext | 2.3.7 | - | IRQ 1 keyboard (ps2kbdonly=1) |
| 24 | False | VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Trackpad.kext | 2.3.7 | - | Disabled (touchpad uses VoodooI2C) |
| 25 | False | VoodooPS2Controller.kext/Contents/PlugIns/VoodooPS2Mouse.kext | 2.3.7 | - | Disabled |
| 26 | False | VoodooPS2Controller.kext/Contents/PlugIns/VoodooInput.kext | 1.1.6 | - | Disabled (avoids conflict with VoodooI2C VoodooInput 1.1.7) |
| 27 | True | VoodooI2C.kext/Contents/PlugIns/VoodooI2CServices.kext | 1.0 | - | VoodooI2C dependency |
| 28 | True | VoodooI2C.kext/Contents/PlugIns/VoodooGPIO.kext | 1.2 | - | GPIO interrupt controller |
| 29 | True | VoodooI2C.kext/Contents/PlugIns/VoodooInput.kext | 1.1.7 | - | Multitouch input engine |
| 30 | True | VoodooI2C.kext | 2.9.1 | - | Intel Serial IO I2C bus |
| 31 | True | VoodooI2CHID.kext | 1.0 | - | SYNA32C5 HID touchpad |
| 32 | False | RealtekRTL8822C.kext | 0.0.6 | - | Legacy non-AirPort fallback (disabled) |
| 33 | True | IOSkywalkFamily.kext | 1.0 | 23.0.0 | Legacy Skywalk replacement |
| 34 | True | IO80211FamilyLegacy.kext | 12.0 | 23.0.0 | Legacy IO80211 (CFBundleVersion 1200.12.2b1) |
| 35 | False | AirPort_RTW88.kext | 2.0.0 | 23.0.0 | Disabled 1-toggle Wi-Fi rollback |
| 36 | True | AirPortRTW.kext | 1.3.1 | 23.0.0 | Active Wi-Fi (v1.3.1b5-hp14s.8) |
| 37 | True | BrightnessKeys.kext | 1.0.3 | - | F2/F3 brightness key events |
| 38 | True | HibernationFixup.kext | 1.5.4 | - | Sleep/hibernate helpers |
| 39 | True | HoRNDIS.kext | 9.2 | - | Android USB tethering |
| 40 | True | USBMap.kext | 1.0 | - | Trimmed 9-port map (HS01-04, HS10, SS01-04) |
| 41 | True | BlueToolFixup.kext | 2.7.3 | - | v2.7.3-apfs1 (APFS PageGuard for bluetoothd) |
| 42 | True | RealtekBluetoothFirmware.kext | 1.0.0 | - | RTL8822CE BT firmware (0bda:b00c) |
| 43 | True | RealtekBTPatcher.kext | 1.1.0 | 21.0.0 | HCI patcher (0xEB static addr, cancel fix, LE 5.0) |
| 44 | True | S0ixStandby.kext | 0.10.22 | - | v0.10.22-hp14s.1 (-s0ixrtwpm, -s0ixd3sleep, L1SS diag) |
| 45 | True | DeepIdleInputWake.kext | 1.1.1 | - | Keyboard/trackpad wake from Deep Idle |
| 46 | True | TGLDmic.kext | 0.5.6 | - | Intel SST DMIC (HP 103c:8a1f) |
| 47 | True | RealtekCardReaderFriend.kext | 1.0.5 | - | Shows SD reader as built-in in System Information |
| 48 | True | RealtekCardReader.kext | 0.9.8 | - | Realtek SD card reader driver (physical card untested) |

Ordering invariants verified by [.github/scripts/verify_efi.py](.github/scripts/verify_efi.py):
- Lilu.kext must be the first enabled kext.
- AMFIAnchorInjector.kext and VP9SigningAnchor.kext must load after AMFIAnchor.kext.
- HP14SAudioTapFix.kext loads after AppleALC.kext.
- If switching back to AirPort_RTW88.kext, keep com.apple.iokit.IOSkywalkFamily blocked in Kernel -> Block.

### Kernel -> Block

| Enabled | Identifier | Strategy | MinKernel | Notes |
| :--- | :--- | :--- | :--- | :--- |
| False | com.apple.driver.AppleTyMCEDriver | Disable | - | Template entry, unused |
| True | com.apple.iokit.IOSkywalkFamily | Exclude | 23.0.0 | Required so IOSkywalkFamily 1.0 + IO80211FamilyLegacy load for AirPortRTW / AirPort_RTW88 |

### Kernel -> Emulate

- Cpuid1Data: e5060700 00008000 00000000 00000000
- Cpuid1Mask: ffffffff 0000ff00 00000000 00000000

### Kernel -> Force and Kernel -> Patch

- Kernel -> Force: 2 disabled template entries (IONetworkingFamily, AppleIntel8254XEthernet).
- Kernel -> Patch: 13 disabled template entries (none enabled).

### Kernel -> Quirks and Scheme

- Enabled (True): AppleXcpmCfgLock, CustomSMBIOSGuid, DisableIoMapper, DisableLinkeditJettison, DisableRtcChecksum, ExtendBTFeatureFlags, LapicKernelPanic, PanicNoKextDump, PowerTimeoutKernelPanic, ProvideCurrentCpuInfo
- SetApfsTrimTimeout = -1
- Scheme: CustomKernel = False, FuzzyMatch = True, KernelArch = Auto, KernelCache = Auto

## Misc

### Misc -> Boot

- PickerMode = External, PickerVariant = Acidanthera\GoldenGate, PickerAttributes = 17, PickerAudioAssist = False
- ShowPicker = False, Timeout = 0 (hold Esc or Space at boot to show picker)
- HideAuxiliary = True, HibernateMode = None, LauncherOption = Disabled, ConsoleAttributes = 0

### Misc -> Debug

- Daily boot: AppleDebug = False, ApplePanic = False, DisableWatchDog = False, DisplayDelay = 0, DisplayLevel = 0, LogModules = *, SysReport = False, Target = 0
- For log capture: temporarily set Target = 67 and AppleDebug = True, and enable DebugEnhancer.kext in Kernel -> Add. Revert afterwards.

### Misc -> Security

- AllowSetDefault = True, AuthRestart = False, BlacklistAppleUpdate = True, DmgLoading = Signed, EnablePassword = False, ExposeSensitiveData = 6, ScanPolicy = 0, SecureBootModel = Disabled, Vault = Optional

### Misc -> Tools

Three template entries are disabled (OpenShell.efi, memtest86/BOOTX64.efi, ResetSystem.efi). Only EFI/OC/Tools/OpenShell.efi is stored in this repo.

## NVRAM

WriteFlash = True.

### NVRAM -> Add

- 4D1EDE05-38C7-4A6A-9CC6-4BCCA8B38C14:
  - DefaultBackgroundColor = 00000000
- 4D1FDA02-38C7-4A6A-9CC6-4BCCA8B30102:
  - rtc-blacklist = (empty)
- 7C436110-AB2A-4BBB-A880-FE41995C9F82:
  - ForceDisplayRotationInEFI = 0
  - SystemAudioVolume = 46 (hex data)
  - bluetoothExternalDongleFailed = 00
  - bluetoothHostControllerSwitchBehavior = always
  - bluetoothInternalControllerInfo = 0000000000000000000000000000
  - csr-active-config = 03080000 (required by WhateverXe-Graphics and root-adjacent /Library kext/bundle loading)
  - prev-lang:kbd = 656e2d55533a30 (en-US:0)
  - run-efi-updater = No
  - boot-args (26 unique tokens):

```text
-allow3d -disablegfxfirmware -igfxdvmt -s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -tgldmicadlsvc -btlfxboardid -btlfxallowanyaddr -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells -s0ixecwake -s0ixd3 -s0ixd3sleep -s0ixlpssd3 -s0ixtpmidle -s0ixwifipm -s0ixecfilter -s0ixrtwpm lilucpu=16 -wex-d13-dither rtwcc=ID ps2kbdonly=1 -rtwnoawdlhop
```

### boot-args breakdown

- Core: lilucpu=16
- Graphics / WhateverXe: -allow3d, -disablegfxfirmware, -igfxdvmt, -nodisplaysleepDC6, dc6config=0, -wex-d13-sleep-wells, -wex-d13-dither
- Sleep / S0ixStandby: -s0ixhdapm, s0ixhdapg=0, -s0ixl12, -s0ixclkpm, -s0ixecwake, -s0ixd3, -s0ixd3sleep, -s0ixlpssd3, -s0ixtpmidle, -s0ixwifipm, -s0ixecfilter, -s0ixrtwpm
- Audio / DMIC: -tgldmicadlsvc
- Bluetooth / Wi-Fi: -btlfxboardid, -btlfxallowanyaddr, rtwcc=ID, -rtwnoawdlhop
- Input: ps2kbdonly=1

> [!WARNING]
> Never add -s0ixacnortc on BIOS F.22. Blocking RTC alarms during S0ix causes CMOS Checksum Reset (502) and counterfeit battery warnings on reboot. Keep -nodisplaysleepDC6 dc6config=0 to avoid DC6 EL-null panics.

### NVRAM -> Delete

- 4D1EDE05-38C7-4A6A-9CC6-4BCCA8B38C14: DefaultBackgroundColor
- 4D1FDA02-38C7-4A6A-9CC6-4BCCA8B30102: rtc-blacklist
- 7C436110-AB2A-4BBB-A880-FE41995C9F82: boot-args, ForceDisplayRotationInEFI, bluetoothExternalDongleFailed

## PlatformInfo

- Automatic = True
- UpdateSMBIOSMode = Custom
- Generic:
  - SystemProductName = MacBookPro16,2
  - SpoofVendor = True
  - SystemMemoryStatus = Auto
  - AdviseFeatures = False, MaxBIOSVersion = False, ProcessorType = 0
  - Cleared in git (must be filled locally): SystemSerialNumber, MLB, SystemUUID, ROM (000000000000)

## UEFI

### UEFI -> Drivers (5 enabled, LoadEarly = False)

- OpenRuntime.efi
- HfsPlus.efi
- ResetNvramEntry.efi
- OpenCanopy.efi
- AudioDxe.efi

### UEFI -> APFS, Audio, Output, Quirks

- APFS: EnableJumpstart = True, GlobalConnect = False, HideVerbose = True, JumpstartHotPlug = False, MinDate = -1, MinVersion = -1
- Audio: AudioDevice = PciRoot(0x0)/Pci(0x1f,0x3), AudioOutMask = -1, AudioSupport = True, DisconnectHda = True (speeds AppleHDAController init), MaximumGain = -15, MinimumAssistGain = -30, MinimumAudibleGain = -55, PlayChime = Enabled (note: chime remained silent in tests on RELEASE OpenCore)
- Output: GopPassThrough = Disabled, InitialMode = Auto, ProvideConsoleGop = True, Resolution = Max, TextRenderer = BuiltinGraphics
- Quirks: EnableVectorAcceleration = True, ReleaseUsbOwnership = True, RequestBootVarRouting = True, ResizeGpuBars = -1

## Validation and ESP safety

Before copying EFI changes to a USB test stick or internal ESP (disk0s1):

```sh
plutil -lint EFI/OC/config.plist
python3 .github/scripts/verify_efi.py --mode all
```

- Back up live ESP files before overwriting.
- Test risky kext/SSDT changes on a USB OPENCORE drive first (boot menu F9).
- After copying, confirm SHA-256 matches, remove any AppleDouble (._*) files, and unmount disk0s1 cleanly.

## Post-Install and OS updates

- After first boot: [Post-Install/README.md](Post-Install/README.md) (WhateverXe-Graphics, XeAV1/XeVPx bundles, MetalDriver compute fixes, VALeakFix, TGLDmic.driver, HP14SAudioTapFix, pmset, VoltageShift, Discord settings).
- Before and after macOS updates (plus repo clone commands): [Update-OS/README.md](Update-OS/README.md).
