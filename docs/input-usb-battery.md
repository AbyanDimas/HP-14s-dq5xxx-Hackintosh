# Input, USB Mapping, Battery & Sensors

## 1. Trackpad (`SYNA32C5` over I2C with Native GPIO Interrupt)

- **Hardware:** Synaptics `SYNA32C5` (`PNP0C50`, `06CB:CD50`, `i2cAddress = 44`) on Intel Alder Lake Serial IO I2C `#0`/`#1` (`8086:51e8`, `8086:51e9`).
- **GPIO Controller:** `INTC1055` (`_SB.GPI0`, enabled via `SSDT-GPI0.aml` setting `GPHD = 0` / `_INI` + `SSDT-XOSI.aml` `_OSI -> XOSI` Windows emulation).
- **Driver Stack:**
  - `VoodooI2C.kext` (`2.9.1`) with `VoodooI2CServices`, `VoodooGPIO` (`1.2`), `VoodooInput`
  - `VoodooI2CHID.kext` (`1`)
- **From Polling to Native Interrupt:**
  - Early EFI versions (`v1`–`v3`) used `-vi2c-force-polling`.
  - Current EFI (`v4`) **removes `-vi2c-force-polling`**: `SYNA32C5` runs cleanly in **native GPIO interrupt mode** (`Interrupt Mode = GPIO`, `gpioPin = 6`, `gpioIRQ = 8` on `VoodooI2CHID` / `DeepIdleInputWake` `TpPin = 6`, `TpIrq = 14`), reducing idle CPU overhead while keeping multi-finger macOS trackpad gestures functional.

---

## 2. Keyboard & Hotkeys (`VoodooPS2Controller`)

- **Driver:** `VoodooPS2Controller.kext` (`2.3.7`, `VoodooPS2Keyboard` enabled; `VoodooPS2Trackpad`, `VoodooPS2Mouse`, `VoodooInput` disabled to avoid conflicting with `VoodooI2C`).
- **Brightness keys:** `BrightnessKeys.kext` (`1.0.3`) + ACPI patch `GFX0.DD1F -> DD02`.
- **Untested / Not Yet Implemented Hotkeys:**
  - `F6` mute LED indicator (mute audio works, red LED hardware state not toggled)
  - `F4` display switch, `F12` airplane mode key, `F1` help key

---

## 3. USB Port Map (`USBMap.kext 1.0`)

Mapped for `MacBookPro16,2-XHCI` (`AppleUSBXHCIPCI`, `8086:51ed`, `port-count = 16`):

| Port | Connector (`UsbConnector`) | Port Index | Mapped Purpose / Notes |
| :--- | :---: | :---: | :--- |
| `HS01` | `3` (USB 3 Type-A) | `1` | External USB-A Port #1 |
| `HS02` | `3` (USB 3 Type-A) | `2` | External USB-A Port #2 |
| `HS03` | `255` (Internal) | `3` | Internal Camera (`0408:536c`, HP TrueVision HD Camera) |
| `HS04` | `10` (USB Type-C w/ switch) | `4` | External USB-C Port |
| `HS05`–`HS09` | `255` (Internal) | `5`–`9` | Unused internal stubs (candidate for cleanup in next USBMap revision) |
| `HS10` | `255` (Internal) | `10` | Internal Realtek Bluetooth Radio (`0bda:b00c`) |
| `SS01` | `3` (USB 3 Type-A) | `13` | SuperSpeed USB-A Port #1 |
| `SS02` | `3` (USB 3 Type-A) | `14` | SuperSpeed USB-A Port #2 |
| `SS03` | `10` (USB Type-C) | `15` | SuperSpeed USB-C lane #1 |
| `SS04` | `10` (USB Type-C) | `16` | SuperSpeed USB-C lane #2 |

**Remaining USB / Storage work:**
- Trim unused `HS05`–`HS09` ports and re-verify full USB-C orientation/SuperSpeed lanes via Hackintool.
- Card Reader: Hardware presence/bus (PCIe vs internal USB) needs physical SD card insertion inspection; currently unmapped/unsupported.

---

## 4. Battery & Sensors (`SMCBatteryManager` + `ECEnabler`)

- **Drivers:** `VirtualSMC.kext` (`1.3.8`), `SMCProcessor.kext` (`1.3.8`), `SMCBatteryManager.kext` (`1.3.8`), `ECEnabler.kext` (`1.0.6`), paired with `SSDT-EC.aml` and `SSDT-SBUS-MCHC.aml`.
- **Working:** Battery percentage (`State of Charge`), charge/discharge state, AC wattage (`60W`), Full Charge Capacity (`2203 mAh`), and Cycle Count (`41`).
- **Known Limitations:**
  - `System Information -> Power -> Serial Number` reports literal placeholder string `"SerialNumber"` rather than real DSDT/EC battery serial.
  - Real-time current (`mA`) / power telemetry accuracy and missing fan RPM sensors (standard `SMCProcessor` has no HP EC fan table implementation here).
