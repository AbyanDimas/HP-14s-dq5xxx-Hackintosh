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

## Battery & Sensors

* `VirtualSMC 1.3.8`, `SMCProcessor 1.3.8`, `SMCSuperIO 1.3.8`, `SMCBatteryManager 1.3.8`, `ECEnabler 1.0.6`, plus `SSDT-EC.aml`, `SSDT-SBUS-MCHC.aml`, and `SSDT-BAT0.aml` (`_BIX -> XBIX`, `_BST -> XBST`).
* Working: battery %, charge status, 60W AC wattage, Design Capacity (3620 mAh), Full Charge Capacity (2204 mAh), Cycle Count (42), battery model/serial (`HT03XL` / `L11119-855`), voltage/amperage, and CPU temp/power.
* Missing: no EC fan RPM sensor under HWMonitorSMC.
