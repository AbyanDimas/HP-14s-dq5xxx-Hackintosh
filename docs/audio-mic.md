# Audio & Internal Mic (ALC236 + TGLDmic)

Hardware from Linux SOF/HDA capture (`ACPI-Linux-Dumps/Linux-Dumps/`):
* Controller: Intel Alder Lake PCH-P HD Audio (`8086:51c8`, rev `01`, subsys `103c:8a1f`)
* Codec: Realtek ALC236 (`0x10EC0236`): speakers `0x14`, headphones `0x21`, combo mic `0x19`
* Internal Mic: 2-channel DMIC defined in ACPI NHLT (`nhlt.dat`, `sof-dmesg.txt`)

## Analog Audio (AppleALC 1.9.9)

Configured in `DeviceProperties -> Add`:
```text
PciRoot(0x0)/Pci(0x1f,0x3) -> layout-id = <62000000> (98)
```
Internal speakers, headphone jack switching, and combo jack mic all work out of the box.

## Internal DMIC Array (Custom TGLDmic-Enhanced)

Alder Lake internal DMICs go through the Intel audio DSP (`NHLT`) rather than Realtek HDA pins, so AppleALC alone cannot capture from the built-in laptop mics.

Built from fork [AbyanDimas/TGLDmic-Enhanced](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v1.0.0-hp14s) (upstream `rodrigosalesf/TGLDmic-Enhanced`):
* `kext/TGLDmic/EnhancedChecks.hpp`: added HP `0x8a1f103cu` (`103c:8a1f`) alongside `0x16161025u` in `Enhanced::adlBootCandidate()`
* `hal/TGLDmicDriver.cpp`: bumped `kSafetyOffset` from 256 to 512 frames, adjusted gain range (`-12` to `+18 dB`, default `+10 dB`), and added drop counter logging
* Built `TGLDmic.kext` SHA-256: `ea59ac8a69072fb5396d2bac8e0cadab76adf45f6c21b3d00ee82a62f43be50a` (`CFBundleVersion 0.5.4`), paired with boot-arg `-tgldmicadlsvc`

Result: `Internal Microphone (TGLDmic)` shows up as a 2ch 48 kHz built-in default input device.

## Brightness Keys

HP brightness keys need an ACPI rename so BrightnessKeys.kext (`1.0.3`) catches them alongside `SSDT-PNLF.aml`:
`Notify GFX0.DD1F -> DD02` (`865e5e5e2e4746583044443146` -> `865e5e5e2e4746583044443032`).

## External HDMI Audio (Draft / Paused)

Intel Display Audio (`0x8086281c` on Codec 2) does not bind out of the box on Sonoma `AppleHDA 540.3`. Exploratory `-wex-hdmi-audio` prototype work is saved as a draft so internal ALC236 remains stable: [docs/drafts/hdmi-audio.md](drafts/hdmi-audio.md).
