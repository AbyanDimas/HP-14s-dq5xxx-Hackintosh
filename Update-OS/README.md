# OS Update Guide and Checklist (HP 14s-dq5xxx)

Checklist for updating macOS on HP Laptop 14s-dq5xxx (Board 8A1F, BIOS F.22, Core i3-1215U, OpenCore 1.0.8) currently running Sonoma 14.8.9 (23J631).

> [!CAUTION]
> Several patches in this setup are pinned to exact macOS Sonoma 14.8.9 (23J631) binaries and offsets:
> - XeDRMFix 1.1.2 (SkyLight 0x5ca4add and AppleGVA .02 0x36178d)
> - HPCamFix 1.2.2 (CMIOBaseUnits and AVFCapture format gates)
> - BlueToolFixup 2.7.3-apfs1 (bluetoothd 0x1867c0 / PageGuard)
> - VALeakFix (AppleIntelTGLGraphicsVADriver 16.0.32, LC_UUID 00204000-0263-4092-B483-CC2544D26350)
>
> Test any OS update or kext update with a working USB OpenCore stick ready (F9 boot menu), and verify offsets/anchors after major or point updates before assuming those patches still match.

## Files in this folder

- [README.md](README.md): step-by-step update checklist and post-update checks
- [CLONE_REPOS.md](CLONE_REPOS.md): verified git clone commands, branches, tags, and build entry points for all HP 14s repos and forks
- [clone-all.sh](clone-all.sh): helper script to clone all 16 AbyanDimas repos/forks (plus optional --deps for build/package repos)

## 1. Before updating macOS

1. Save your current state and back up the working internal EFI (disk0s1):

```sh
sw_vers
uname -a
kextstat | grep -v com.apple
ioreg -r -c AirPortRTW -l | grep -E 'DriverBuild|HP14SBuild|REGD_|CHAN_WIDTH'
ioreg -r -c HP14SSMC -l | grep -E 'HP14SSMCVersion|HP14SFanRPM|HP14STempC|HP14SSen1TempC'
ls -la /Library/Extensions /Library/GPUBundles /Library/Audio/Plug-Ins/HAL
shasum -a 256 /Library/GPUBundles/XeAV1.bundle/Contents/MacOS/XeAV1 \
  /Library/GPUBundles/XeVPx.bundle/Contents/MacOS/XeVPx \
  /Library/GPUBundles/AppleIntelTGLGraphicsMTLDriver.bundle/Contents/MacOS/AppleIntelTGLGraphicsMTLDriver \
  /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle/Contents/MacOS/AppleIntelTGLGraphicsVADriver \
  /Library/Audio/Plug-Ins/HAL/TGLDmic.driver/Contents/MacOS/TGLDmic 2>/dev/null || true
```

2. Mount disk0s1 and copy the entire EFI folder to a safe backup directory (for example ~/Desktop/efi_backup_YYYYMMDD), then unmount disk0s1. Keep a separate untouched FAT32 USB OpenCore stick for rollback via F9.
3. Clone all source repos locally so you can inspect or rebuild any kext if an OS update breaks an offset or hook. See [CLONE_REPOS.md](CLONE_REPOS.md) or run:

```sh
./Update-OS/clone-all.sh ~/hp14s-repos
# Include MacKernelSDK, WhateverXe-Graphics, and VoltageShift:
./Update-OS/clone-all.sh --deps ~/hp14s-repos
```

4. Check OpenCore configuration rules before touching EFI:
   - Run plutil -lint EFI/OC/config.plist and python3 .github/scripts/verify_efi.py --mode all.
   - Keep Lilu.kext 1.7.3 (16 KiB trampoline fork, v1.7.3-hp14s.16k) first in Kernel -> Add.
   - Keep AMFIAnchor.kext before AMFIAnchorInjector.kext and VP9SigningAnchor.kext.
   - Keep HP14SAudioTapFix.kext after AppleALC.kext.
   - Keep com.apple.iokit.IOSkywalkFamily blocked in Kernel -> Block (Strategy = Exclude, MinKernel = 23.0.0) while using AirPortRTW or AirPort_RTW88.
   - Keep SecureBootModel = Disabled and csr-active-config = 03080000 for WhateverXe-Graphics and /Library payloads.
   - Never add -s0ixacnortc on BIOS F.22 (causes CMOS Checksum Reset 502).
   - Keep -nodisplaysleepDC6 dc6config=0 to prevent DC6 EL-null kernel panics.
   - Remember PlatformInfo serial fields are empty in git; copy your local SMBIOS into any freshly cloned config.plist before booting.

## 2. Installing a macOS point update (Sonoma 14.8.x)

1. Verify your backup USB EFI boots cleanly into Sonoma.
2. Run the macOS update from System Settings -> General -> Software Update (or softwareupdate).
3. If the updater reboots into OpenCore Installer entries, let it complete using your working EFI (hold Esc/Space at boot if ShowPicker = False).
4. After reaching the desktop, do not assume /Library files survived. Proceed to section 3.

## 3. After a macOS update

1. Re-apply VoltageShift LaunchDaemon and pmset flags:

```sh
./Post-Install/restore-after-update.sh
```

2. Check /Library/Extensions and /Library/GPUBundles. If wiped or overwritten by the update:
   - Reinstall [WhateverXe-Graphics-0.4.6.pkg](https://github.com/b00t0x/WhateverXe-Graphics/releases) (or a newer release verified for your macOS build), approve extensions if prompted, rebuild kernel collection if required, and reboot.
   - Reinstall XeAV1.bundle and XeVPx.bundle from [AbyanDimas/XeAV1](https://github.com/AbyanDimas/XeAV1) and [AbyanDimas/XeVPx](https://github.com/AbyanDimas/XeVPx).
   - Reinstall TGLDmic.driver to /Library/Audio/Plug-Ins/HAL/ from [AbyanDimas/TGLDmic-Enhanced v0.5.6-hp14s](https://github.com/AbyanDimas/TGLDmic-Enhanced/releases/tag/v0.5.6-hp14s) and restart coreaudiod if missing.
3. Check MetalDriver compute patches:

```sh
./Post-Install/MetalDriver/patch_mtl_compute.sh status
```

Only run sudo ./Post-Install/MetalDriver/patch_mtl_compute.sh apply if status reports original (not unknown) and your local HP14S VP9 Software Signing certificate is available in your login keychain.

4. Check VALeakFix against AppleIntelTGLGraphicsVADriver LC_UUID before re-applying:

```sh
otool -l /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle/Contents/MacOS/AppleIntelTGLGraphicsVADriver | grep -A2 LC_UUID
otool -L /Library/GPUBundles/AppleIntelTGLGraphicsVADriver.bundle/Contents/MacOS/P | grep VALeakFix || echo "VALeakFix not loaded"
```

VALeakFix is verified for AppleIntelTGLGraphicsVADriver 16.0.32 (LC_UUID 00204000-0263-4092-B483-CC2544D26350, stock SHA-256 c7bdb82ebca8796d0cb92672858651b2534146a8d44349c6faa3643446483d00). See [docs/drafts/vadriver-leak-fix.md](../docs/drafts/vadriver-leak-fix.md) for backup and rollback commands.

5. Note on ESP updates: if you update any .kext or .aml on disk0s1, always test on USB OPENCORE first, back up live ESP files, verify SHA-256 matches byte-for-byte, remove AppleDouble (._*) files, and confirm disk0s1 reports Mounted: No afterward.

## 4. Major macOS upgrade checks (Sequoia 15 / Tahoe 26)

This repo targets macOS Sonoma 14.8.9 (23J631). Before attempting a major OS version upgrade, inspect these items from the cloned repos in [CLONE_REPOS.md](CLONE_REPOS.md):

- WhateverXe / WhateverXe-Graphics: confirm the upstream release supports the target macOS version and check -wex-d13-sleep-wells / -wex-d13-dither compatibility.
- XeDRMFix, HPCamFix, and BlueToolFixup: re-verify dyld_shared_cache_x86_64h (SkyLight, AppleGVA, CMIOBaseUnits, AVFCapture) and /usr/sbin/bluetoothd byte anchors and APFS PageGuard hook targets. (XeDRMFix and HPCamFix list KernelVersion::BigSur through Sequoia; BlueToolFixup 2.7.3-apfs1 targets Sonoma 14.8.9 specifically.)
- VALeakFix: confirm AppleIntelTGLGraphicsVADriver LC_UUID and vtable addresses; do not apply if the binary version changed.
- AirPort-RTW, IOSkywalkFamily, IO80211FamilyLegacy, and Kernel -> Block: check whether legacy Skywalk/IO80211 kexts still load cleanly on the target macOS version (note upstream AirPort-RTW main moved past 1.3.1-beta.5 to v1.3.1).
- RealtekBluetoothFirmware: upstream PR #4 rebases general fixes onto v1.0.3 (includes Tahoe USB I/O routing upstream); internal EFI currently uses hp14s-btp-1.1.0 (v1.1.0-hp14s).
- TGLDmic-Enhanced: upstream v1.0.0 was tested on Tahoe 26.7.3 on Acer A515-57; keep HP 14s checks (103c:8a1f, 00:16.0 HECI check, S5 shutdown hook) when rebasing.
- HP14SAudioTapFix: confirm AppleHDAEngine::publishAvailableFormatsForVirtualStream signature and return type (uint32_t IOReturn) on the target macOS version.
- S0ixStandby: upstream has newer releases beyond 0.10.22; re-port -s0ixrtwpm and -s0ixd3sleep if upgrading, and never add -s0ixacnortc on BIOS F.22.
- AMFIAnchor (0.1.2) and AMFIAnchorInjector (1.0.0) and VP9SigningAnchor (1.0.0): all three set MaxKernel = 25.99.99 in EFI/OC/config.plist.

## 5. Post-update verification commands

```sh
sw_vers
ioreg -r -c WhateverXe -l | grep -E 'TGLHangFixGate|WEXDisplay13DitherEnabled'
ioreg -r -c XeDRMFix -l | grep -E 'XeDRMFixVersion|PageGuardActive|EvictionErrors|RevalidationFailures'
ioreg -r -c HPCamFix -l | grep -E 'HPCamFixPageGuardActive|EvictionErrors|RevalidationFailures'
ioreg -r -c BlueToolFixup -l | grep -E 'PageGuardVersion|PageGuardActive|EvictionErrors'
ioreg -r -c AirPortRTW -l | grep -E 'DriverBuild|HP14SBuild|REGD_|CHAN_WIDTH|COEX_'
ioreg -r -c RealtekBTPatcher -l | grep -E 'Version|RandomAddrValid|CancelFix|IdleMs'
ioreg -r -c HP14SSMC -l | grep -E 'HP14SSMCVersion|HP14SFanRPM|HP14STempC|HP14SSen1TempC|HP14SGlitchCount'
ioreg -r -c TGLDmic -l | grep -E 'CSMEState|State'
sudo launchctl print system/com.hp14s.voltageshift.power | head -n 20
pmset -g
log show --last 10m --predicate 'eventMessage CONTAINS "hash_mismatch" OR eventMessage CONTAINS "decmpfs" OR eventMessage CONTAINS "not enough executable" OR eventMessage CONTAINS "stalling for detach"'
```

Compare against known-good outputs in [docs/status.md](../docs/status.md). For rollback paths, boot from the untouched USB OPENCORE stick (F9) or restore your Desktop EFI backup to disk0s1.
