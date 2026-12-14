# Draft: Alder Lake-U HDMI Audio (`0x8086281c`) Research Notes

Status: **WIP / Paused (rolled back from active EFI)**
Date: 2026-12-15
Target: HP Laptop 14s-dq5xxx (`8086:46b3` UHD Graphics, HDEF `8086:51c8`, Sonoma `14.8.9` `23J631`, `AppleHDA 540.3`)

External HDMI **video** is fixed on `WhateverXe 0.9.0` (`accb891`), while external HDMI **audio** (`-wex-hdmi-audio`) was reverted from the active EFI so internal **Realtek ALC236** speakers/jack audio and **TGLDmic** work reliably without regression.

Saved consolidated WIP patch (against `WhateverXe` `accb891`): [hdmi-audio-wip.patch](hdmi-audio-wip.patch)

---

## 1. Hardware & Codec Topology

Captured from `ioreg` on `HDEF@1F,3` (`pci8086,51c8`, subsys `103c:8a1f`):

| Codec Address | Device / ID | Revision | Role | AppleHDA Driver |
| :--- | :--- | :--- | :--- | :--- |
| `0` | Realtek ALC236 (`0x10EC0236`) | `0x100002` | Internal speakers, headphone jack, combo mic (`alc-layout-id = 13` -> `LayoutID = 7`) | `AppleHDADriver` |
| `2` | Intel Display Audio (`0x8086281c`) | `0x100000` | Digital audio over DDI B HDMI (`pin 0x06`) and Type-C (`0x0A`–`0x0F`), converters `0x03, 0x05, 0x07, 0x09` | `AppleHDAHDMI_DPDriver` |

---

## 2. Root Obstacles on Sonoma `AppleHDA 540.3`

1. **No Function Group Match:** `AppleHDAFunctionGroupFactory` (`AppleHDA 540.3`) only matches legacy Intel display codec IDs (`0x80862805`–`0x8086280B`, `AppleHDAFunctionGroup_80862807 = 0` active). Codec 2 falls back to generic `AppleHDAFunctionGroup`, where `pathMapCanBeConstructedByDiscovery()` returns `false`.
2. **Display-side Codec Wake & Pin Activation:** Without waking the iDisp side (`AUDIO_PIN_BUF_CTL` `0x48414` bit 31, `0x65F10` bit 15 pulse) and enabling all Intel codec pins (`NID 0x02`, verbs `0xF81` / `0x781`), verb probes fail and converters report missing/incomplete caps (`0xF00` `0x0A`/`0x0B`).
3. **HDMI Sink Detection, ELD & DIP InfoFrame:** External framebuffers (`connector-type` `0x400`/`0x800`) require reading EDID audio descriptors (`fbGetDDCBlock`), publishing `audio-codec-info` with the active DDI pin (`0x60400 + 0x1000 * pipe` -> `pin 0x06` for DDI B), writing ELD to transcoder MMIO (`0x650C0`/`0x65050`/`0x650B4`), and sending CEA-861 HDMI Audio InfoFrame (`0x84, 0x01, 0x0A, csum, cc, ...`) instead of DP Audio InfoFrame on HDMI sinks.
4. **D3 Idle Power-Down on Disconnect:** Because generic `AppleHDAFunctionGroup` uses `idlePowerLevel = 3` instead of `AppleHDAFunctionGroup_80862807`'s power handling, unplugging HDMI puts `0x8086281c` into D3 (`wrapFGSetPower` test targeted vtable `+0x188` `__ZN21AppleHDAFunctionGroup13setPowerStateEjb`). Without keeping it responsive across hotplug, subsequent verbs time out (`Sound assertion in IOHDACodecDevice at line 146`).

---

## 3. What Worked vs. Why We Rolled Back

* **Observed Working (`41c8fb52`):**
  * `AppleHDAEngineOutputDP` was created at `01:00:01.208` (`createEngineCalls = 1`, `createEngineLastRet = 0`, `pin = 0x06`, `codec = 2`, `conn = 0x08`).
  * `S0ix` idle sleep/wake remained intact (`Sleep Count: 1`, `Dark Wake Count: 0`, `User Wake Count: 1`).
* **Blocking Regression on Internal Audio (`ALC236`):**
  * On both `41c8fb52` (HDMI connected at boot, `00:59:37.629 -> 00:59:42.631`) and `998d78c1` (no HDMI connected at boot, `01:26:51.801 -> 01:26:56.803`), `AppleHDAHDMI_DPDriver` finished `IOAudioDevice::start` first, and then `AppleHDADriver` (Codec 0, `ALC236`) aborted `IOAudioDevice::initHardware` immediately after `setManufacturerName` without initializing any `IOAudioEngine`, followed 5.0 seconds later by `IOAudioDevice::stop` (`protectedWaitForPowerOn` timeout).
  * By contrast, in the `00:48:04` boot (`7c7605da`), `AppleHDADriver` (`ALC236`) entered `initHardware` while `AppleHDAHDMI_DPDriver` was still starting and both engines initialized (`AppleHDAEngineInput`/`AppleHDAEngineOutput` came up normally).

---

## 4. Next Steps When Revisiting HDMI Audio

1. Instrument / disassemble the exact failure branch inside `AppleHDADriver::initHardwareAction` (`0x13e80f5a`–`0x13e810c8` in `SystemKernelExtensions.kc` `AppleHDA 540.3`) between `IOPMUnattendedWakePowerState = 0` (`setManufacturerName`) and `constructAudioEngineArray` (`0x13e85e7e`) to see which check rejects `Codec 0` after `Codec 2` initializes first.
2. Verify `WEXHDMIAudioDiscover` behavior (`wrapCanDiscover` was invoked twice for `0x8086281c`) and ensure `-wex-hdmi-audio` hooks (`wrapCGStart`, `wrapFGSetPower`, `wrapFBEvent`, `wakeAt`) never disturb `Codec 0` ownership, workloop, or `AppleALC` layout/pin configuration.
3. Re-test on `hp14s`:
   * Internal `ALC236` speakers + jack + `TGLDmic` with and without HDMI plugged at boot.
   * HDMI audio playback (`WEXHDMIAudioRoute` status `= 1`) and audible monitor output.
   * HDMI hotplug -> unplug -> replug engine recovery without `IOHDACodecDevice` line 146 assertions.
   * Full `S0ix` sleep/wake with HDMI connected and disconnected.
