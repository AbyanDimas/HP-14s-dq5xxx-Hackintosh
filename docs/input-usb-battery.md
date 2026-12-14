# Input, USB Mapping, Battery & Sensors

## Trackpad (SYNA32C5 Native GPIO Interrupt)

* Hardware: Synaptics `SYNA32C5` (`PNP0C50`, `06CB:CD50`, `i2cAddress=44`) on Intel Serial IO I2C `8086:51e8`/`51e9`, GPIO `INTC1055`.
* Setup: `SSDT-GPI0.aml` + `SSDT-XOSI.aml` (`_OSI -> XOSI`), `VoodooI2C 2.9.1` (+ `VoodooI2CServices`, `VoodooGPIO 1.2`, `VoodooInput`), `VoodooI2CHID 1`.
* Note: `-vi2c-force-polling` was removed in v4.0.0. Touchpad runs cleanly in native GPIO interrupt mode (`gpioPin=6`, `gpioIRQ=8`), saving idle CPU cycles.

## Keyboard & Function Keys

* `VoodooPS2Controller.kext` (2.3.7) with only `VoodooPS2Keyboard.kext` enabled (`VoodooPS2Trackpad`, `Mouse`, and PS2 `VoodooInput` disabled to avoid clashing with VoodooI2C).
* Brightness keys work via `BrightnessKeys.kext` (1.0.3) + `GFX0.DD1F -> DD02` rename.
* Still missing: F6 mute LED indicator toggle, F1 help, F4 display switch, F12 airplane mode key.

## USB Map (`USBMap.kext 1.0`)

Mapped for `MacBookPro16,2-XHCI` (`8086:51ed`, `port-count = 16`):
* `HS01`, `HS02`, `SS01`, `SS02` (`UsbConnector = 3`): external USB-A ports
* `HS04`, `SS03`, `SS04` (`UsbConnector = 10`): external USB-C port
* `HS03` (`UsbConnector = 255`): HP TrueVision HD Camera (`0408:536c`)
* `HS10` (`UsbConnector = 255`): Realtek Bluetooth Radio (`0bda:b00c`)
* `HS05`..`HS09` (`UsbConnector = 255`): unused internal stubs left to clean up in a future USBMap pass

Card reader support has not been mapped/verified yet.

## Battery & Sensors

* `VirtualSMC 1.3.8`, `SMCProcessor 1.3.8`, `SMCBatteryManager 1.3.8`, `ECEnabler 1.0.6`, plus `SSDT-EC.aml` and `SSDT-SBUS-MCHC.aml`.
* Working: battery %, charge status, 60W AC wattage, Full Charge Capacity (2203 mAh), Cycle Count (41), CPU temp/power.
* Missing/incomplete: battery serial reports literal `"SerialNumber"`, charge/discharge current readout is partial, and there is no EC fan RPM sensor under HWMonitorSMC.
