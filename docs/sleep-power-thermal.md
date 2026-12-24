# Sleep, Deep Idle (S0ix), Thermal and Fan Management

HP Laptop 14s-dq5xxx uses Modern Standby (S0ix) in firmware with no legacy S3 support.

## Sleep and wake stack (v4.4.0)

- ACPI: SSDT-DEEPIDLE.aml (enables LPS0 / _GPE LXEN on Darwin)
- Kexts: [S0ixStandby 0.10.22-hp14s.1](https://github.com/AbyanDimas/S0ixStandby/releases/tag/v0.10.22-hp14s.1) (SHA-256 53846785c937c1c78a9a2174ff1715ea6813e488848a074472f3141e7ceac308), DeepIdleInputWake 1.1.1, HibernationFixup 1.5.4
- Boot-args: -s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells -s0ixecwake -s0ixd3 -s0ixd3sleep -s0ixlpssd3 -s0ixtpmidle -s0ixwifipm -s0ixecfilter -s0ixrtwpm
- Debug note: -s0ixpcidump is omitted in production config.plist. Do not enable s0ixtrace= without a specific reason (traceSetup stays off by default, zero CMOS writes).
- pmset profile: hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1 (battery: lowpowermode 1 lessbright 1 displaysleep 5).

### S0ixStandby 0.10.22-hp14s.1 port notes

Upstream S0ixStandby 0.10.22 did not include two flags required on HP 14s-dq5xxx, so branch hp14s-0.10.22 in [AbyanDimas/S0ixStandby](https://github.com/AbyanDimas/S0ixStandby) ports them forward from hp14s-0.10.3:
- -s0ixrtwpm: handles RTL8822CE DBI 0x0719 (CLKREQ_SW_EN | L1_SW_EN, CLKREQ_N_PAD) during sleep/wake without touching the Wi-Fi kext.
- -s0ixd3sleep: keeps driverless PCI devices 00:04.0 (8086:461d DPTF) and 00:08.0 (8086:464f GNA0) in D0 while awake and transitions them to D3hot only during sleep, while keeping upstream 0.10.22 PME_En/PME_Status cleanup.
- Read-only RTL8822CE L1SS diagnostics: walks PCIe extended cap 0x001E on 01:00.0 and parent root port 00:1c.0 (SPB), publishing EP/RP LnkCtl, DevCtl2, and L1Sub1.
- Never add -s0ixacnortc on BIOS F.22: blocking RTC alarms during S0ix causes CMOS Checksum Reset (502) and counterfeit battery warnings on reboot.

Note: S0ixStandby 0.10.22 Release binary strips local symbols (__realmain/__antimain/__start/__stop) while keeping _kmod_info; it is verified loaded and active via kextstat and IORegistry.

### Redacted live sleep/wake excerpt (internal EFI, 2026-12-24 13:25:50 -> 13:26:19)

29 s software sleep on battery (19% -> 19%) with Bluetooth earbuds connected (A2DP/HFP):
```text
Wake from Deep Idle [CDNVA] : due to /User Using BATT (Charge:19%)
Last sleep type = 7   Last DSM entry/exit = Yes
Last C-state percent: PC10=99%  CC7=99%
Last wake source: GPE 0x6e (EC), GPE 0x70, GPE 0x71
EC filter totals: 1 sleeps, 0 ignored wakes, 0 queries ignored
HDA PCI power state: PMCSR D3(0x000b)/D3(0x000b), PGCTL 0x1b->0x00, CGCTL 0x00->0xfb09ff
LPSS 00:15.0: D3 at sleep, D3 at halt; 00:15.1: D3 at sleep, D3 at halt
GPU state after sleep: retained (status page / execlist mode)
Display DMC at sleep/wake: loaded (0x9fa1f55e / 0x8fa1f55e)
PCI-PM L1.2: 00:1c.0 -> 01:00.0 armed, 00:1d.0 -> 02:00.0 armed
RTL8822CE L1SS: EP LnkCtl=0x0143 DevCtl2=0x0400 L1Sub1=0x406e000f | RP LnkCtl=0x0043 DevCtl2=0x0400 L1Sub1=0x406e281f
Last SLP_S0 blockers at halt: ("SPB")   Last residency us = 0
```

Remaining power-efficiency item: PCH SLP_S0 stays 0 us solely because SPB (root port 00:1c.0 -> RTL8822CE 01:00.0) stays powered at halt despite PC10 = 99%.

## Fan metadata, EC thermal sensors and HP WMI (HP14SSMC 1.1.3)

[HP14SSMC 1.1.3](https://github.com/AbyanDimas/HP14SSMC/releases/tag/v1.1.3) (SHA-256 f7c95c52c74cdd36882d735221e07afc6261942bf1a132691a04c3aa45f4804e) fills the sensor gap left by SMCSuperIO generic EC:
- Non-colliding fan metadata: F0ID ("CPU Fan"), F0Md (0 auto / 1 boost), F0Mn (0 from FMIN), F0Mx (dynamic max(FMAX=5000, peak) with 2-sample debounce capped at 7000 RPM to filter transient FRSP glitches like 7272), F0Tg (tracks live RPM in auto mode so Stats no longer shows Target speed: -1.0). Automatically skips FNum/F0Ac when SMCSuperIO owns ec-device = generic (scans gIODTPlane LPCB@1F first).
- Inverted DSDT FRSP decode: 480000 / raw matches SMCSuperIO F0Ac within ~0.2% (5393 vs 5404 RPM live).
- Thermal keys: TA0P from TZ01._TMP (sp78) and TS0P from OEM INTC1046 SEN1._TMP (sp78).
- Read-only HP WMI telemetry: GTPS (thermal profile), GSAS (AC status), GBCC (charge control), GBCO (HP Battery Care mode), GBMF (battery/thermal fault bit), GHKS (hotkey byte EC0.SFHK), GFRC (camera/VT-d/KBLS/SAPS). SBCC is intentionally omitted because its DSDT loop has no timeout.
- Opt-in controls: -hp14ssmcfanctrl (TZ01.FSSP max boost via setProperties, reverted on sleep/shutdown/stop) and optional SSDT-HP14S-THRM.aml (WMID.STPM for hp14sprofile=0..3).
- Safe EC design: uses IOACPIPlatformDevice::evaluateObject only (zero raw 0x62/0x66 I/O, zero WSMI calls, lock-free reads in VirtualSMC IOSimpleLock).

Verified live on internal EFI (post-sleep):
```text
HP14SSMCVersion="1.1.3"  HP14SFanOwnedBySMCSuperIO=Yes
HP14SFanRPM=5393  HP14SFanPeriodCheck=5393  HP14SFanPeakObservedRpm=5454
HP14STempC=58 (TA0P)  HP14SSen1TempC=51 (TS0P)  HP14SGlitchCount=0  HP14SLiveReadErrors=0
Stats smc fans: Actual 5390.0  Minimal -1.0  Maximum 5454.0  Target 5393.0  Mode: automatic
```
Notes: Stats prints Minimal speed -1.0 because it treats F0Mn = 0.0 as unset. HP14SBatteryFault = Yes reflects physical battery condition (Service Recommended, ~2427/3620 mAh, 62 cycles).

## CPU power and 400 MHz charging drops

Firmware leaves CFG Lock = 1 (handled via AppleXcpmCfgLock) and locks MSR 0x1FC (0x00FC005B). Under heavy load while fast-charging, the EC can assert PROCHOT and briefly clamp CPU frequency to 400 MHz. VoltageShift (Post-Install/VoltageShift/apply_power.sh) caps PL1/PL2 at 20W/30W on AC or 12W/18W in Low Power Mode.
