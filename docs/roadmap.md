# Next Improvements & Known Gaps

Tracked items beyond the current stable Sonoma `14.8.9` (`v4.0.0`) baseline:

## High Priority
- **Deep S0ix / Auto-Hibernate (`PC10` / `SLP_S0` > 0%):**
  - Investigate DMC firmware / Display13 DC6 safety (`-nodisplaysleepDC6`) and PCIe/PCH blockers (`SPI/eSPI`, `SPB`, `CSE`) to reduce overnight battery drain during sleep, and test safe `hibernatemode` auto-hibernate on critical battery.
- **USB Port Refinement & SD Card Reader:**
  - Remove unused `HS05`–`HS09` stubs in `USBMap.kext`, verify Type-C orientation/SS performance in Hackintool, and check whether the laptop's card reader enumerates over USB/PCIe when an SD card is inserted.
- **Battery EC Fields & Sensors:**
  - Patch DSDT/EC battery serial and current (`mA`) / cycle reporting, and research EC fan RPM sensor exposure (e.g., `SMCSuperIO` / custom EC sensor plugin for `HWMonitorSMC2`).
- **Networking (`AirPort_RTW88`):**
  - Connected RSSI-triggered smart single/multi-channel roam scan (`rssi < -75 dBm`).
  - Silent beacon-loss / dead-link watchdog in `RTW88IEEE80211`.
  - Sonoma `14.8.9` `apple80211_ioctl` struct size audit (`xnoah222/Airport_RTW88#4`).
  - Actual 40/80 MHz link-rate / MCS reporting in `fillScanResultFromBSS()`.
- **Hardware Codecs:**
  - Research VP8 / VP9 / AV1 VideoToolbox decode exposure if supported by community `WhateverXe` / VA branches.

## Low Priority / Optional
- **External HDMI Output:** Resolve severe glitching on HDMI hotplug without regressing S0ix sleep/wake stability.
- **HP Function Keys:** Implement ACPI/EC LED feedback for `F6` (mute indicator LED) plus `F1`, `F4`, and `F12`.
- **Cosmetic PCIe DeviceProperties:** Add clean `PCI` System Information metadata entries without changing driver matching.
