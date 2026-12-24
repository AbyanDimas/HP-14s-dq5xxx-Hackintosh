# Input, USB Mapping, Camera, Battery and Sensors

## Trackpad (SYNA32C5 native GPIO interrupt)

- Hardware: Synaptics SYNA32C5 (PNP0C50, 06CB:CD50, i2cAddress 44) on Intel Serial IO I2C 8086:51e8/51e9, GPIO INTC1055.
- Stack: SSDT-GPI0.aml + SSDT-XOSI.aml (_OSI -> XOSI), VoodooI2C 2.9.1 (+ VoodooI2CServices, VoodooGPIO 1.2, VoodooInput 1.1.7), VoodooI2CHID 1.
- Runs in native GPIO IRQ mode (no -vi2c-force-polling needed), ReportInterval 8000 (125 Hz), 5-finger multitouch.
- Active palm rejection and gestures: PalmNoAction When Typing = 1, OutsidezoneNoAction When Typing = 1, TrackpadHandResting = Yes, QuietTimeAfterTyping = 100 ms; pinch, rotate, 3/4/5-finger gestures enabled.
- Useful optional properties in VoodooI2CHID: QuietTimeAfterTyping (raise to 300-500 ms if needed), ProcessUSBMouseStopsTrackpad, ProcessBluetoothMouseStopsTrackpad, TrackpadThreeFingerDrag.

## Keyboard, ps2kbdonly=1 and Fn key findings

- Stack: VoodooPS2Controller 2.3.7 with only VoodooPS2Keyboard enabled (VoodooPS2Trackpad, Mouse, and PS2 VoodooInput disabled to avoid colliding with VoodooI2C).
- ps2kbdonly=1 skips probing the unused PS/2 Aux/mouse controller; keyboard remains fully interrupt-driven (IRQ 1) and safe for continuous 8+ hour use.
- Current layout settings: Swap command and option = True, Make Application key into right windows = True, Make Application key into Apple Fn key = False, Swap capslock and left control = False, SleepPressTime = 0, LogScanCodes = 0.
- Optional VoodooPS2Keyboard properties: Make Application key into Apple Fn key (maps Menu/App key to macOS Globe/Fn), Custom PS2 Map / Custom ADB Map, Breakless PS2, Function Keys Standard/Special, SleepPressTime (ms hold guard), Swap capslock and left control, LogScanCodes = 1 (temporary discovery).
- Brightness keys work via BrightnessKeys 1.0.3 (REL-103-2023-04-03) + GFX0.DD1F -> DD02 rename. Still missing: F6 mute LED toggle, F1 help, F4 display switch, F12 airplane mode key.
- DeepIdleInputWake 1.1.1 (REL-111-2026-12-11) wake-control boot-args: -diwdbg, -diwoff, -diwnokbd, -diwnotp, -diwnolid, -diwnofullwake, -diwnotpfullwake, -diwbeta.
- Physical Fn key DSDT audit (hp14s Board 8A1F, HPQ8001 / EC0): no ACPI _Qxx query exists for pressing standalone Fn (_Q0D is Fn+F4 display switch, _Q10/_Q11 brightness, _Q15 wireless, _Q61/_Q62 WMI 0x1D, _Q63 backlight, _Q84/_Q86/_Q8E/_Q8F/_Q99 empty; FNKY is Action Keys mode; SFHK is WMI hotkey status). Whether HPQ8001 emits any raw PS/2 scancode on standalone Fn has not yet been tested with LogScanCodes = 1; until then, Emoji & Symbols works natively via Ctrl + Cmd + Space (labeled Ctrl + Alt + Space because Swap command and option = True), or via a remapped Globe/Fn key.

## USB map (USBMap.kext 1.0) and card reader

Internal EFI keeps the trimmed 9-port map for MacBookPro16,2-XHCI (8086:51ed, unused HS05..HS09 removed):
- HS01, HS02, SS01, SS02 (UsbConnector = 3): external USB-A ports
- HS04, SS03, SS04 (UsbConnector = 10): external USB-C port
- HS03 (UsbConnector = 255): HP TrueVision HD Camera (0408:536c)
- HS10 (UsbConnector = 255): Realtek Bluetooth Radio (0bda:b00c)

RealtekCardReader 0.9.8 + RealtekCardReaderFriend 1.0.5 load cleanly; physical SD card testing remains pending (no card tested).

## Internal camera (HPCamFix 1.2.2)

- Hardware: Quanta HP TrueVision HD Camera (0408:536c) on HS03 (8086:51ed).
- [HPCamFix 1.2.2](https://github.com/AbyanDimas/HPCamFix/releases/tag/v1.2.2) (SHA-256 b9461c7af189b72a0615787f899bbea2f926bd4f0933568f77fe0d61ec354cb1) keeps the deterministic HS03 UsbConnectable = OSNumber(1, 8) boot-race fix and CMIOBaseUnits / AVFCapture format-gate overrides, and adds APFS compressed-page PageGuard 1.2.2-apfs1 (CMIOBaseUnits and dyld_shared_cache_x86_64h are both UF_COMPRESSED = 0x80020; checks !tainted before patching, pre-evicts neighbour pages on _vnode_pagein, restores original bytes on revalidation).
- Boot-args: -hpcamfixoff, -hpcamfixdbg, -hpcamfixnoeffects, -hpcamnoevict, -hpcamnorevalidate.
- Live verification on internal EFI: HPCamFixPageGuardActive = Yes, PatchedPages = 1, EvictionErrors = 0, RevalidationFailures = 0; HP TrueVision HD Camera enumerates normally.

## Battery and CPU sensors

- VirtualSMC 1.3.8, [SMCProcessor 1.3.9](https://github.com/AbyanDimas/VirtualSMC/releases/tag/v1.3.9-hp14s) (SHA-256 c36aa2ff5c8843786cce4e96fea95afa019159068b0c3469054cff21841bcdbc), SMCSuperIO 1.3.8, custom [SMCBatteryManager 1.3.9](https://github.com/AbyanDimas/VirtualSMC/releases/tag/v1.3.9-hp14s), [HP14SSMC 1.1.3](https://github.com/AbyanDimas/HP14SSMC/releases/tag/v1.1.3), ECEnabler 1.0.6, plus SSDT-EC.aml, SSDT-SBUS-MCHC.aml, SSDT-BAT0.aml (_BIX -> XBIX, _BST -> XBST, _Q20 -> XQ20), and optional SSDT-HP14S-THRM.aml.
- SMCProcessor 1.3.9 (HP14SRaplFix = Yes): fixes the concurrent-reader race (e.g. Stats + HWMonitorSMC2 polling inside 500 ms) where energyAfter == energyBefore overwrote valid PC* wattage with 0.00 W, and fixes 32-bit MSR energy wraparound. Verified flicker-free across repeated 0.5 s sampling (PC0C 0.50 -> 2.19 -> 5.41 W, PCPR 4.56 -> 5.92 -> 10.22 W).
- Battery (HT03XL / L11119-855): instant AC plug/unplug detection, EC-glitch debounce, TB0T temperature, per-cell voltage, cycle count, DesignCapacity (3620 mAh), hardware ETA. Current physical battery reports Service Recommended (~2427/3620 mAh, 62 cycles), which accurately sets HP14SBatteryFault = Yes.
- Known upstream/hardware limits (not faked): TC0G/TC0J are constant 0 in upstream SMCProcessor; TC1C..TC2C cover the 2 P-cores (TC0D/TC0P report the hottest die temperature across all cores); PC3C/PCEC are unused on i3-1215U; Stats CLI shows B0AC = 0.0 and F0Mn = -1.0 despite real AppleSmartBattery amperage and F0Mn = 0.0.
