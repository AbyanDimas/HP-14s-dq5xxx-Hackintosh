# OpenCore Configuration Notes (HP 14s-dq5xxx)

OpenCore 1.0.8 setup for HP Laptop 14s-dq5xxx (Board 8A1F, BIOS F.22, Core i3-1215U) running macOS Sonoma 14.8.9 (23J631).

> [!CAUTION]
> Hobby archive only. PlatformInfo serial fields (SystemSerialNumber, MLB, SystemUUID, ROM) have been zeroed/cleared across config.plist and all release archives.

## Platform

* OpenCore 1.0.8
* SMBIOS: MacBookPro16,2
* CPU: Core i3-1215U (2P + 4E, CPUID 906A4, CFG Lock enabled)
* iGPU: Intel UHD Graphics 8086:46b3 (rev 0x0c, 64 EU)

## BIOS Settings (F.22)

* Disable Secure Boot and Fast Boot
* Enable Virtualization Technology (VTx), UEFI Boot, USB Boot
* VT-d and CFG Lock remain firmware-locked and are handled in OpenCore (DisableIoMapper and AppleXcpmCfgLock)

## OpenCore Sections

### ACPI -> Add
* SSDT-EC.aml: fake ACID0001 EC under _SB.PC00.LPCB
* SSDT-USBX.aml: USB power limits
* SSDT-PLUG-ALT.aml: plugin-type=1 on processor nodes for XCPM
* SSDT-RTCAWAC.aml: legacy RTC STAS=1
* SSDT-PNLF.aml: backlight device for internal eDP display
* SSDT-XOSI.aml: Windows OSI emulation so I2C devices attach properly
* SSDT-SBUS-MCHC.aml: MCHC and SBUS.BUS0 devices
* SSDT-GPI0.aml: sets GPHD=0 in _SB.GPI0._INI for SYNA32C5 GPIO interrupt routing
* SSDT-DEEPIDLE.aml: LPS0 / _GPE LXEN hooks for S0ixStandby
* SSDT-BAT0.aml: HT03XL battery telemetry (_BIX/_BST cleanup with L11119-855 serial and DesignCapacity)
* SSDT-HP14S-THRM.aml: optional HP WMI thermal profile helper for HP14SSMC

### ACPI -> Patch & Quirks
* PNLF to XNLF (`504e4c46` -> `584e4c46`)
* _OSI to XOSI (`5f4f5349` -> `584f5349`)
* Brightness keys `Notify GFX0.DD1F -> DD02` (`865e5e5e2e4746583044443146` -> `865e5e5e2e4746583044443032`)
* BAT0 `_BIX` to `XBIX` and `_BST` to `XBST` renames for SSDT-BAT0.aml
* Quirks: ResetLogoStatus = True

### Booter -> Quirks
AvoidRuntimeDefrag, DevirtualiseMmio, EnableSafeModeSlide, FixupAppleEfiImages, ProtectUefiServices, ProvideCustomSlide, RebuildAppleMemoryMap, SyncRuntimePermissions enabled; ResizeAppleGpuBars = -1.

### DeviceProperties -> Add
* `PciRoot(0x0)/Pci(0x2,0x0)`: `framebuffer-patch-enable = 01000000`, `framebuffer-stolenmem = 0000c003` (64 MB)
* `PciRoot(0x0)/Pci(0x1f,0x3)`: `layout-id = 62000000` (98)
* Cosmetic PCI entries across `00:00.0`, `00:04.0`, `00:08.0`, `00:14.2`, `00:15.0/1`, `00:16.0`, `00:1c.0/00:00.0`, `00:1d.0/00:00.0`, `00:1f.0/4/5`

### Kernel -> Block / Emulate / Quirks
* Block: `com.apple.iokit.IOSkywalkFamily` (Enabled = True) so IOSkywalkFamily 1.0 + IO80211FamilyLegacy attach AirPortRTW (AirPort_RTW88 kept disabled as rollback)
* Emulate: Cpuid1Data `e5060700 00008000 00000000 00000000`, Cpuid1Mask `ffffffff 0000ff00 00000000 00000000`
* Quirks: AppleXcpmCfgLock, CustomSMBIOSGuid, DisableIoMapper, DisableLinkeditJettison, DisableRtcChecksum, ExtendBTFeatureFlags, LapicKernelPanic, PanicNoKextDump, PowerTimeoutKernelPanic, ProvideCurrentCpuInfo; SetApfsTrimTimeout = -1

### Misc -> Security & NVRAM
* SecureBootModel = Disabled
* csr-active-config = `03080000`
* Bluetooth NVRAM keys: bluetoothExternalDongleFailed = `00`, bluetoothHostControllerSwitchBehavior = `always`, bluetoothInternalControllerInfo = `0000000000000000000000000000`
* boot-args:
  ```text
  -allow3d -disablegfxfirmware -igfxdvmt -s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -tgldmicadlsvc -btlfxboardid -btlfxallowanyaddr -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells -s0ixecwake -s0ixd3 -s0ixd3sleep -s0ixlpssd3 -s0ixtpmidle -s0ixwifipm -s0ixecfilter -s0ixrtwpm lilucpu=16 -wex-d13-dither rtwcc=ID ps2kbdonly=1 -rtwnoawdlhop
  ```
* `Misc -> Debug`: `AppleDebug = False`, `ApplePanic = False`, `DisableWatchDog = False`, `DisplayLevel = 0`, `Target = 0` for clean daily boots (`DebugEnhancer.kext` also stays disabled in `Kernel -> Add`; re-enable `Target = 67` / `AppleDebug = True` / `DebugEnhancer` when capturing R&D logs).

### UEFI
Drivers: OpenRuntime.efi, HfsPlus.efi, ResetNvramEntry.efi, OpenCanopy.efi, AudioDxe.efi.
Quirks: EnableVectorAcceleration, ReleaseUsbOwnership, RequestBootVarRouting, ResizeGpuBars = -1.

## Post-Install
See [Post-Install/README.md](Post-Install/README.md) after first boot for WhateverXe-Graphics, pmset, VoltageShift, and SMBIOS regeneration.
