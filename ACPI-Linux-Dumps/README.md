# ACPI Tables & Linux Hardware Dumps

Raw firmware tables and Linux kernel telemetry captured from **HP Laptop 14s-dq5xxx** (`Board 8A1F`, `BIOS F.22`, Core `i3-1215U`).

## Contents

### `ACPI-Tables/`
Compiled OpenCore SSDT patches matching `EFI/OC/ACPI/`:
* `SSDT-EC.aml`: Fake Embedded Controller (`ACID0001`) under `_SB.PC00.LPCB`
* `SSDT-USBX.aml`: USB power supply properties
* `SSDT-PLUG-ALT.aml`: XCPM CPU power management (`plugin-type = 1`)
* `SSDT-RTCAWAC.aml`: AWAC / RTC enablement (`STAS = 1`)
* `SSDT-PNLF.aml`: Internal eDP display backlight device
* `SSDT-XOSI.aml`: Windows `_OSI` emulation for I2C HID
* `SSDT-SBUS-MCHC.aml`: `MCHC` and `SBUS.BUS0` devices
* `SSDT-GPI0.aml`: Enables `GPI0` (`GPHD = 0`) for native GPIO interrupt routing (`SYNA32C5`)
* `SSDT-DEEPIDLE.aml`: `LPS0` / `_GPE` `LXEN` Deep Idle hooks

### `Linux-Dumps/`
* `dsdt.dat`: Raw firmware DSDT AML dump (`/sys/firmware/acpi/tables/DSDT`, decompile with `iasl -d dsdt.dat`)
* `nhlt.dat`: Intel Non-HD Audio Link Table (`0xF4E` bytes, 2ch DMIC + BT SSP mask `0x4`)
* `lspci.txt`: Full `lspci -vvv` dump (iGPU `8086:46b3`, I2C `51e8`/`51e9`, Audio `51c8`, RTL8822CE `10ec:c822`, SK hynix NVMe `1c5c:1d59`)
* `sof-dmesg.txt` & `sof-ipc3-trace.txt`: Intel SOF IPC3 initialization log, `ALC236` pins (`0x14` speaker, `0x21` HP, `0x19` mic), and DMIC geometry
* `arecord-list.txt`: ALSA capture device enumeration (`sof-hda-dsp`)
* `bt-usb.txt` & `bt-dmesg.txt`: USB descriptors (`0bda:b00c` Realtek Bluetooth Radio) and Linux `rtl_bt/rtl8822cu_fw.bin` firmware load trace
