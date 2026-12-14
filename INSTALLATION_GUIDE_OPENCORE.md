# OpenCore Configuration & Installation Notes — HP Laptop 14s-dq5xxx

Detailed configuration reference for the **HP Laptop 14s-dq5xxx** (`Board 8A1F`, `BIOS F.22`, Intel Core `i3-1215U`, Alder Lake-U) running **macOS Sonoma `14.8.9` (`23J631`)** on **OpenCore `1.0.8`**.

> [!CAUTION]
> Personal hobby archive only. **Not recommended for general installation.** `SMBIOS` serial fields (`SystemSerialNumber`, `MLB`, `SystemUUID`, `ROM`) have been wiped from `EFI/OC/config.plist` and release archives — you would need your own SMBIOS values if experimenting, at your own risk.

---

## 1. Platform & Reference Links

- **OpenCore Version:** `1.0.8`
- **Target SMBIOS:** `MacBookPro16,2`
- **CPU:** Intel Core `i3-1215U` (2P + 4E, `906A4`, CFG Lock `= 1`) — spoofed via `Cpuid1Data`/`Cpuid1Mask` + `CpuTopologyRebuild`
- **iGPU:** Intel UHD Graphics (`8086:46b3`, rev `0x0c`, 64 EU) — driven by custom `WhateverXe 0.8.7` + `WhateverXe-Graphics-0.4.6.pkg`

---

## 2. BIOS Setup (HP `F.22`)

Enter HP BIOS (`F10`) and configure:

- **Disable:**
  - Secure Boot
  - Fast Boot (if present)
  - VT-d (or keep enabled with `DisableIoMapper = True`)
- **Enable:**
  - Virtualization Technology (VTx)
  - UEFI Boot Mode / USB Boot
- **Unchanged / Firmware-Locked (handled by OpenCore):**
  - `CFG Lock = 1` -> handled via `Kernel -> Quirks -> AppleXcpmCfgLock = True`
  - `MSR 0x1FC` (`BD PROCHOT`) -> locked by firmware

---

## 3. OpenCore Section-by-Section Summary

### 3.1 `ACPI -> Add`

| SSDT | Role |
| :--- | :--- |
| `SSDT-EC.aml` | Fake `ACID0001` Embedded Controller under `_SB.PC00.LPCB` (Darwin only) |
| `SSDT-USBX.aml` | USB power properties (`kUSBSleepPowerSupply`, `kUSBWakePowerSupply`, limits) |
| `SSDT-PLUG-ALT.aml` | Injects `plugin-type = 1` on `ACPI0007` processor nodes for XCPM |
| `SSDT-RTCAWAC.aml` | Enables legacy RTC via `STAS = 1` on Alder Lake AWAC systems |
| `SSDT-PNLF.aml` | Defines `PNLF` backlight device (`_UID`) for internal eDP brightness control |
| `SSDT-XOSI.aml` | Emulates Windows `_OSI` (`Windows 2000`–`2021`) so I2C devices stay active |
| `SSDT-SBUS-MCHC.aml` | Defines `MCHC` + `BUS0` under `_SB.PC00.SBUS` for SMBus support |
| `SSDT-GPI0.aml` | Sets `GPHD = 0` during `_SB.GPI0._INI` to enable GPIO interrupt pinning for `SYNA32C5` |
| `SSDT-DEEPIDLE.aml` | Enables `LPS0` / `_GPE` `LXEN` Deep Idle handling for `S0ixStandby` |

### 3.2 `ACPI -> Patch` & `ACPI -> Quirks`

| Patch Comment | Find (Hex) | Replace (Hex) | Purpose |
| :--- | :--- | :--- | :--- |
| `PNLF to XNLF Rename` | `504e4c46` | `584e4c46` | Avoids collision with OEM `PNLF` |
| `_OSI to XOSI rename - requires SSDT-XOSI.aml` | `5f4f5349` | `584f5349` | Routes OS checks to `SSDT-XOSI.aml` |
| `Brightness keys: Notify GFX0.DD1F -> DD02` | `865e5e5e2e4746583044443146` | `865e5e5e2e4746583044443032` | Maps HP brightness hotkeys for `BrightnessKeys.kext` |

- `ACPI -> Quirks`: `ResetLogoStatus = True` (all others `False`).

### 3.3 `Booter -> Quirks`

Active (`True` unless noted): `AvoidRuntimeDefrag`, `DevirtualiseMmio`, `EnableSafeModeSlide`, `FixupAppleEfiImages`, `ProtectUefiServices`, `ProvideCustomSlide`, `RebuildAppleMemoryMap`, `SyncRuntimePermissions`; `ResizeAppleGpuBars = -1`.

### 3.4 `DeviceProperties -> Add`

- **`PciRoot(0x0)/Pci(0x2,0x0)` (Intel UHD Graphics `8086:46b3`):**
  - `framebuffer-patch-enable` = `01000000`
  - `framebuffer-stolenmem` = `0000c003` (`64 MB`)
- **`PciRoot(0x0)/Pci(0x1f,0x3)` (Realtek ALC236 Audio):**
  - `layout-id` = `0d000000` (`13`)

### 3.5 `Kernel -> Add / Block / Emulate / Quirks`

- **`Kernel -> Block`:** `com.apple.iokit.IOSkywalkFamily` (`Enabled = True`) — required on Sonoma so `IOSkywalkFamily 1.0` + `IO80211FamilyLegacy 1200.12.2b1` attach `AirPort_RTW88.kext`.
- **`Kernel -> Emulate` (Alder Lake CPUID spoof):**
  - `Cpuid1Data`: `e5060700 00008000 00000000 00000000`
  - `Cpuid1Mask`: `ffffffff 0000ff00 00000000 00000000`
- **`Kernel -> Quirks` (`True`):**
  - `AppleXcpmCfgLock`, `CustomSMBIOSGuid`, `DisableIoMapper`, `DisableLinkeditJettison`, `DisableRtcChecksum`, `ExtendBTFeatureFlags`, `LapicKernelPanic`, `PanicNoKextDump`, `PowerTimeoutKernelPanic`, `ProvideCurrentCpuInfo`, `SetApfsTrimTimeout = -1`

### 3.6 `Misc -> Security` & `NVRAM`

- `Misc -> Security -> SecureBootModel`: `Disabled` (required for `WhateverXe` `/Library/Extensions` + `AMFIAnchor` setup)
- `NVRAM -> Add -> 7C436110-AB2A-4BBB-A880-FE41995C9F82`:
  - `csr-active-config` = `03080000`
  - `bluetoothExternalDongleFailed` = `00`
  - `bluetoothHostControllerSwitchBehavior` = `always`
  - `bluetoothInternalControllerInfo` = `0000000000000000000000000000`
  - `boot-args`:
    ```text
    -allow3d -disablegfxfirmware -igfxdvmt -s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -tgldmicadlsvc -btlfxboardid -btlfxallowanyaddr -nodisplaysleepDC6 -noDC9 dc6config=0 -wex-d13-sleep-wells -s0ixecwake -wex-noccs
    ```

### 3.7 `UEFI -> Drivers` & `UEFI -> Quirks`

- **Drivers:** `OpenRuntime.efi`, `HfsPlus.efi`, `ResetNvramEntry.efi`, `OpenCanopy.efi`, `AudioDxe.efi`
- **Quirks:** `EnableVectorAcceleration = True`, `ReleaseUsbOwnership = True`, `RequestBootVarRouting = True`, `ResizeGpuBars = -1`

---

## 4. Post-Installation Checklist

See [Post-Install/README.md](Post-Install/README.md) for:
1. Installing `WhateverXe-Graphics-0.4.6.pkg` (`/Library/Extensions` & `/Library/GPUBundles`)
2. Applying `pmset` power settings
3. Installing `VoltageShift` + `apply_power.sh` LaunchDaemon (`PL1=20W / PL2=30W` AC, `12W / 18W` LPM)
4. Replacing wiped `PlatformInfo -> Generic` fields (`SystemSerialNumber`, `MLB`, `SystemUUID`, `ROM`) before booting
