# Next Improvements & Known Issues

Open items beyond the current Sonoma 14.8.9 (v4.2.0) build:

* **S0ix (`SLP_S0`):** `PC10` now reaches 98-99%, while PCH `SLP_S0` remains 0 us due to the `SPB` (`00:1c.0` / RTL8822CE root port) blocker at halt.
* **USB & Card Reader:** physically test the SD card reader and USB-C port with real devices/media.
* **Sensors:** look into EC fan RPM reporting under HWMonitorSMC.
* **Networking (`AirPort_RTW88`):** connected RSSI-threshold roam scan (`< -75 dBm`), silent beacon-loss watchdog, Sonoma 14.8.9 `apple80211_ioctl` struct size audit (`xnoah222/Airport_RTW88#4`), and 40/80 MHz link-rate reporting.
* **Video Codecs:** VP9 (`XeVP9` + `-wex-vp9` + `VP9SigningAnchor.kext`) and AV1 (`AbyanDimas/XeAV1` `v1.0.3`: `XeAV1.kext` + `XeAV1.bundle` + `XeAV1Ldr`) hardware decode are now integrated. Next VP9 step: migrate to a standalone `VTRegisterVideoDecoderWithInfo('vp09')` + Gen12 HCP repo matching `XeAV1`. See [TODO.md](../TODO.md) for DarkWake/BT follow-up items.
* **Low Priority:** external HDMI audio output (WIP paused/reverted to keep ALC236 stable; see [HDMI Audio Research Draft](drafts/hdmi-audio.md)), HP F6 mute LED + F1/F4/F12 keys.
