# HP 14s-dq5xxx Repositories and Clone Commands

Every URL, branch, and tag below was checked directly against GitHub remotes on 2026-12-30. Use [clone-all.sh](clone-all.sh) to clone the full set into one directory without overwriting existing folders.

## Quick clone with helper script

```sh
# Clone all 16 AbyanDimas repos and forks to ~/hp14s-repos
./Update-OS/clone-all.sh ~/hp14s-repos

# Also clone MacKernelSDK, WhateverXe-Graphics, and VoltageShift
./Update-OS/clone-all.sh --deps ~/hp14s-repos
```

## Own repos (6)

| Repo | Branch | Latest tag | Clone command |
| :--- | :--- | :--- | :--- |
| HP-14s-dq5xxx-Hackintosh | dev | v4.4.0 | git clone -b dev https://github.com/AbyanDimas/HP-14s-dq5xxx-Hackintosh.git |
| HP14SSMC | main | v1.1.3 | git clone -b main https://github.com/AbyanDimas/HP14SSMC.git |
| XeDRMFix | main | v1.1.2 | git clone -b main https://github.com/AbyanDimas/XeDRMFix.git |
| HPCamFix | main | v1.2.2 | git clone -b main https://github.com/AbyanDimas/HPCamFix.git |
| XeAV1 | main | v1.0.5 | git clone -b main https://github.com/AbyanDimas/XeAV1.git |
| XeVPx | main | v1.2.2 | git clone -b main https://github.com/AbyanDimas/XeVPx.git |

```sh
git clone -b dev https://github.com/AbyanDimas/HP-14s-dq5xxx-Hackintosh.git
git clone -b main https://github.com/AbyanDimas/HP14SSMC.git
git clone -b main https://github.com/AbyanDimas/XeDRMFix.git
git clone -b main https://github.com/AbyanDimas/HPCamFix.git
git clone -b main https://github.com/AbyanDimas/XeAV1.git
git clone -b main https://github.com/AbyanDimas/XeVPx.git
```

## Forks (10)

| Repo | Branch used on HP 14s | Tag | Notes |
| :--- | :--- | :--- | :--- |
| AirPort-RTW | hp14s-1.3.1b5 | v1.3.1b5-hp14s.8 | Default branch on GitHub is main (v1.3.1); HP 14s patches sit on hp14s-1.3.1b5 |
| Realtek-AirPort-Family | main | v2.0.0-hp14s | Disabled 1-toggle Wi-Fi rollback (AirPort_RTW88.kext) |
| RealtekBluetoothFirmware | hp14s-btp-1.1.0 | v1.1.0-hp14s | Internal EFI uses hp14s-btp-1.1.0; feat/safety-hardening-and-hci-tests is open as upstream PR #4 |
| BrcmPatchRAM | hp14s-2.7.3-apfs1 | v2.7.3-apfs1 | Tag v2.7.3-apfs1 matches internal EFI (4836cd16...); branch HEAD adds Dec 25 USB-only patches |
| Lilu | hp14s-1.7.3-16k | v1.7.3-hp14s.16k | Raises TempExecutableMemorySize from 4096 to 16384 bytes |
| WhateverXe | hp14s-0.9.0 | v0.9.2-hp14s.2 | TGLHangFix counters, Display13 sleep wells and spatial dither |
| VirtualSMC | master | v1.3.9-hp14s | SMCProcessor RAPL fix and SMCBatteryManager debounce/AC fallback |
| S0ixStandby | hp14s-0.10.22 | v0.10.22-hp14s.1 | Ports -s0ixrtwpm, -s0ixd3sleep, and RTL8822CE L1SS diagnostics |
| TGLDmic-Enhanced | main | v0.5.6-hp14s | HP 103c:8a1f, S0ix recovery, 00:16.0 HECI check, S5 shutdown cleanup |
| AppleALC | master | - | Adds Realtek ALC236 layout-id 98 for 103c:8a1f |

```sh
git clone -b hp14s-1.3.1b5 https://github.com/AbyanDimas/AirPort-RTW.git
git clone -b main https://github.com/AbyanDimas/Realtek-AirPort-Family.git
git clone -b hp14s-btp-1.1.0 https://github.com/AbyanDimas/RealtekBluetoothFirmware.git
git clone -b hp14s-2.7.3-apfs1 https://github.com/AbyanDimas/BrcmPatchRAM.git
git clone -b hp14s-1.7.3-16k https://github.com/AbyanDimas/Lilu.git
git clone -b hp14s-0.9.0 https://github.com/AbyanDimas/WhateverXe.git
git clone -b master https://github.com/AbyanDimas/VirtualSMC.git
git clone -b hp14s-0.10.22 https://github.com/AbyanDimas/S0ixStandby.git
git clone -b main https://github.com/AbyanDimas/TGLDmic-Enhanced.git
git clone -b master https://github.com/AbyanDimas/AppleALC.git
```

## Build dependencies and upstream packages (3)

```sh
git clone -b master https://github.com/acidanthera/MacKernelSDK.git
git clone -b main https://github.com/b00t0x/WhateverXe-Graphics.git
git clone -b master https://github.com/sicreative/VoltageShift.git
```

Latest verified tags checked on 2026-12-30:
- WhateverXe-Graphics: v0.4.6 (install the .pkg from GitHub Releases rather than cloning source for normal installs)
- MacKernelSDK: master (3f75008)
- VoltageShift: master (a4b02eb, no git tags)

## Verified local build and test entry points

Commands confirmed directly from each repo's Makefile or README:

- HP-14s-dq5xxx-Hackintosh:
  - plutil -lint EFI/OC/config.plist
  - python3 .github/scripts/verify_efi.py --mode all
- HP14SSMC:
  - make test
  - make all SCRATCH=/path/to/deps (or SDK=... LILU=... VSMC=...)
  - make acpi (compiles optional SSDT-HP14S-THRM.aml via iasl -ve)
- XeAV1:
  - make all test
  - make kext MACKERNELSDK=/path/to/MacKernelSDK LILU_RES=/path/to/Lilu.kext/Contents/Resources
  - make dist MACKERNELSDK=/path/to/MacKernelSDK LILU_RES=/path/to/Lilu.kext/Contents/Resources
- XeVPx:
  - make all test
  - make kext MACKERNELSDK=/path/to/MacKernelSDK LILU_RES=/path/to/Lilu.kext/Contents/Resources
  - make dist MACKERNELSDK=/path/to/MacKernelSDK LILU_RES=/path/to/Lilu.kext/Contents/Resources
- AirPort-RTW:
  - make airport
  - python3 tests/check_regd.py && python3 tests/check_chanwidth.py && python3 tests/check_hp14s_enhancements.py
- Post-Install/HP14SAudioTapFix:
  - clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined Post-Install/HP14SAudioTapFix/test_tap_filter.cpp -o /tmp/atf_test && /tmp/atf_test
- VALeakFix (docs/drafts/VALeakFix.c):
  - clang -arch x86_64 -dynamiclib -O2 -Wall -Wextra -Werror -install_name @loader_path/VALeakFix -o VALeakFix.dylib docs/drafts/VALeakFix.c

For repos not listed above (Lilu, VirtualSMC, AppleALC, WhateverXe, BrcmPatchRAM, RealtekBluetoothFirmware, Realtek-AirPort-Family, S0ixStandby, TGLDmic-Enhanced, HPCamFix, XeDRMFix), check each cloned repo's own README.md and Makefile/build.sh.
