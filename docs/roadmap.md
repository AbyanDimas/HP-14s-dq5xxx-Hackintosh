# Next Improvements & Known Issues

Open items beyond the current Sonoma 14.8.9 (v4.1.0-pre) build:

* **S0ix (`SLP_S0`):** `PC10` now reaches 98-99%, while PCH `SLP_S0` remains 0 us due to the `SPB` (`00:1c.0` / RTL8822CE root port) blocker at halt.
* **USB & Card Reader:** physically test the SD card reader and USB-C port with real devices/media.
* **Sensors:** look into EC fan RPM reporting under HWMonitorSMC.
* **Networking (`AirPort_RTW88`):** connected RSSI-threshold roam scan (`< -75 dBm`), silent beacon-loss watchdog, Sonoma 14.8.9 `apple80211_ioctl` struct size audit (`xnoah222/Airport_RTW88#4`), and 40/80 MHz link-rate reporting.
* **Video Codecs:** test hardware VP9 (`XeVP9` + `IOGVAXDecode` on `WhateverXe`) on Sonoma 14.8.9; hardware AV1/VP8 has no Intel macOS driver/VideoToolbox path.
* **Low Priority:** external HDMI display output (currently glitches on hotplug), HP F6 mute LED + F1/F4/F12 keys.
