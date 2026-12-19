# Input, USB Mapping, Battery & Sensors

## Trackpad (SYNA32C5 Native GPIO Interrupt)

* Hardware: Synaptics `SYNA32C5` (`PNP0C50`, `06CB:CD50`, `i2cAddress=44`) on Intel Serial IO I2C `8086:51e8`/`51e9`, GPIO `INTC1055`.
* Setup: `SSDT-GPI0.aml` + `SSDT-XOSI.aml` (`_OSI -> XOSI`), `VoodooI2C 2.9.1` (+ `VoodooI2CServices`, `VoodooGPIO 1.2`, `VoodooInput`), `VoodooI2CHID 1`.
* Note: `-vi2c-force-polling` was removed in v4.0.0. Touchpad runs cleanly in native GPIO interrupt mode (`gpioPin=6`, `gpioIRQ=8`), saving idle CPU cycles.

## Keyboard & Function Keys

* `VoodooPS2Controller.kext` (2.3.7) with only `VoodooPS2Keyboard.kext` enabled (`VoodooPS2Trackpad`, `Mouse`, and PS2 `VoodooInput` disabled to avoid clashing with VoodooI2C).
* Brightness keys work via `BrightnessKeys.kext` (1.0.3) + `GFX0.DD1F -> DD02` rename.
* Still missing: F6 mute LED indicator toggle, F1 help, F4 display switch, F12 airplane mode key.

## USB Map (`USBMap.kext 1.0`) & Card Reader

Mapped for `MacBookPro16,2-XHCI` (`8086:51ed`, unused `HS05`..`HS09` stubs removed):
* `HS01`, `HS02`, `SS01`, `SS02` (`UsbConnector = 3`): external USB-A ports
* `HS04`, `SS03`, `SS04` (`UsbConnector = 10`): external USB-C port
* `HS03` (`UsbConnector = 255`): HP TrueVision HD Camera (`0408:536c`)
* `HS10` (`UsbConnector = 255`): Realtek Bluetooth Radio (`0bda:b00c`)

Card reader support loads `RealtekCardReader.kext` (`0.9.8`) + `RealtekCardReaderFriend.kext` (`1.0.5`) cleanly in `ioreg`, though physical SD card and USB-C hardware testing remain pending.

## Internal Camera (`HPCamFix.kext 1.2.1`)

* Hardware: Quanta `HP TrueVision HD Camera` (`0408:536c`) on `HS03` (`8086:51ed`).
* Issue: `USBMap.kext` (`AppleUSBHostMergeProperties`) can race with `AppleUSBXHCI::createPorts()`, dropping `HS03` across reboots when ACPI `_UPC` marks it non-connectable.
* Fix: custom Lilu plugin `HPCamFix.kext` (`1.2.1`, SHA-256 `f40fee7d7b3995f981dc4d0a517acb64fa8d166b63ae072914c94fce5efa3a60`, [AbyanDimas/HPCamFix](https://github.com/AbyanDimas/HPCamFix)) hooks `AppleUSBXHCIPCI::createPortPropertyTable` and `getPortPropertyTable` with `kextList[0].sys = {true, false}` so it attaches even when `AppleUSBXHCIPCI` is preloaded in `BootKernelExtensions.kc`. It uses an `8086:51ed` / `HS03` fallback, restores `UsbConnectable = OSNumber(1, 8)`, and publishes `HPCamFixCPPT` / `HPCamFixGPPT` in `ioreg` (`"HPCamFixCPPT" = "restored-mapped"` verified live).
* Boot-args: `-hpcamfixoff`, `-hpcamfixdbg`, `-hpcamfixnoeffects`.

## Battery & Sensors

* `VirtualSMC 1.3.8`, `SMCProcessor 1.3.8`, `SMCSuperIO 1.3.8`, custom-patched `SMCBatteryManager 1.3.9`, `ECEnabler 1.0.6` (loaded before `SMCBatteryManager.kext`), plus `SSDT-EC.aml`, `SSDT-SBUS-MCHC.aml`, and `SSDT-BAT0.aml` (`_BIX -> XBIX`, `_BST -> XBST`, `_Q20 -> XQ20`).
* SmartBattery & EC reliability fixes:
  * `_Q20 -> XQ20` eliminates `[PNOT] AE_NOT_FOUND` on Darwin and suppresses redundant 1-second EC poll notifications while keeping AC/charging state transitions instant.
  * `CBIS` / `CBSS` supplement methods expose hardware SBS `0x16` telemetry with bounded reads (`SMRX`) and `ERAM` fallbacks: battery temperature (`TB0T`), signed average current (`BSSAverageRate`, disabling `QuickPoll` storms), hardware ETA (`TimeToFull` / `TimeToEmpty`), charge level, manufacture date, and charging voltage/current.
  * `SMCBatteryManager.kext` adds `_STA`/`_BST`/`_PSR` EC-glitch debouncing (preventing false `Battery removed` resets), removes the upstream fallback that forced `ExternalConnected = true` when an ACPI AC adapter (`ADP1`) exists, reports per-cell voltage, rate-limits unchanged alarms, and drains SMBus transactions within ~4 ms.
* Working: battery %, instant AC plug/unplug detection, charge status, battery temperature (`TB0T`), Design Capacity (`3620 mAh`), Full Charge Capacity, Cycle Count (`BCLC`), battery model/part (`HT03XL` / `L11119-855`), per-cell voltage, voltage/amperage, ETA, and CPU temp/power.
* Missing: no EC fan RPM sensor under HWMonitorSMC.
