# Next Improvements & Known Issues

Open items beyond the current Sonoma 14.8.9 (v4.0.0) build:

* **S0ix & Auto-Hibernate:** investigate Display13 DC6 / DMC options (`-nodisplaysleepDC6`) and PCIe/PCH blockers (`SPI/eSPI`, `SPB`, `CSE`) so `PC10 / SLP_S0` rises above 0%, then test auto-hibernate on low battery or extended sleep.
* **USB & Card Reader:** remove unused `HS05`-`HS09` stubs in `USBMap.kext`, test Type-C orientation/SS lanes in Hackintool, and check whether the card reader enumerates over USB or PCIe with an SD card inserted.
* **Battery & Sensors:** patch DSDT/EC battery serial and current telemetry, and look into EC fan RPM reporting.
* **Networking (`AirPort_RTW88`):** connected RSSI-threshold roam scan (`< -75 dBm`), silent beacon-loss watchdog, Sonoma 14.8.9 `apple80211_ioctl` struct size audit (`xnoah222/Airport_RTW88#4`), and 40/80 MHz link-rate reporting.
* **Video Codecs:** look into VP8 / VP9 / AV1 VideoToolbox exposure if supported in newer community WhateverXe/VA branches.
* **Low Priority:** external HDMI display output (currently glitches on hotplug), HP F6 mute LED + F1/F4/F12 keys, cosmetic PCIe entries.
