# Audio & Internal Microphone (`ALC236` + `TGLDmic`)

## 1. Hardware Discovery (Linux SOF & Codec Dump)

From the Linux `6.x` SOF / HDA capture (`ACPI-Linux-Dumps/Linux-Dumps/`):
- **Controller:** Intel Alder Lake PCH-P High Definition Audio (`8086:51c8`, rev `01`, subsys `103c:8a1f`)
- **Analog Codec:** Realtek `ALC236` (`0x10EC0236`, subsys `103c:8a1f`)
  - Speaker out node: `0x14`
  - Headphone out node: `0x21`
  - Combo jack external Mic node: `0x19`
- **Digital Microphones:** 2-channel DMIC exposed in ACPI `NHLT` (`nhlt.dat`, `sof-dmesg.txt`: `DMICs detected in NHLT tables: 2`, `sof-adl.ri` topology `sof-hda-generic-2ch.tplg`).

---

## 2. macOS Driver Configuration

### 2.1 Speakers, Headphone Jack & Combo Mic (`AppleALC 1.9.8`)
Injected via OpenCore `DeviceProperties -> Add`:
```text
PciRoot(0x0)/Pci(0x1f,0x3) -> layout-id = <0d000000> (layout-id = 13)
```
Result in macOS `Audio`:
- `Built-in Output`: `Apple Inc.` (`Internal Speakers`, `48000 Hz`, 2ch) — working, switches cleanly to Headphones when plugged in.
- `Built-in Microphone`: `Apple Inc.` (2ch, combo jack).

### 2.2 Internal Laptop Microphone Array (`TGLDmic 0.5.2`)
Alder Lake internal DMICs are routed through the Intel Audio DSP (`NHLT` table), not directly exposed on the Realtek HDA pin complex, so `AppleALC` alone leaves the built-in laptop mic dead.
- **Kext:** `TGLDmic.kext` (`0.5.2`, `com.labrouss.TGLDmic`)
- **Required `boot-args`:** `-tgldmicadlsvc` (enables Alder Lake DSP DMIC capture service matching `NHLT` table `nhlt.dat`).
- **Result (`system_profiler SPAudioDataType`):**
  - `Internal Microphone (TGLDmic)`: `Default Input Device = Yes`, `Input Channels = 2`, `48000 Hz`, `Built-in`.

### 2.3 Brightness Key Integration Note
Hardware brightness keys (`F2`/`F3` on HP) do not directly fire `DD02` by default without renaming the ACPI notifier target in `config.plist`:
- `ACPI -> Patch`: `Brightness keys: Notify GFX0.DD1F -> DD02`
  - Find: `865e5e5e2e4746583044443146`
  - Replace: `865e5e5e2e4746583044443032`
- Paired with `BrightnessKeys.kext` (`1.0.3`) and `SSDT-PNLF.aml`.
