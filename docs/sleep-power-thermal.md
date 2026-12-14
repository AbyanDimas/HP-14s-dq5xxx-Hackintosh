# Sleep, Deep Idle (S0ix) & Thermal Management

HP 14s-dq5xxx uses Modern Standby (S0ix) in firmware with no legacy S3 support.

## Sleep / Wake Setup

* ACPI: `SSDT-DEEPIDLE.aml` (enables `LPS0` / `_GPE` `LXEN` on Darwin)
* Kexts: `S0ixStandby.kext` (0.10.3 custom build), `DeepIdleInputWake.kext` (1.1.1), `HibernationFixup.kext` (1.5.4)
* Boot-args: `-s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -nodisplaysleepDC6 dc6config=0 -wex-d13-sleep-wells -s0ixecwake -s0ixd3 -s0ixd3sleep -s0ixlpssd3 -s0ixtpmidle -s0ixwifipm -s0ixecfilter -s0ixrtwpm` (add `-s0ixpcidump` only when capturing PCIe/LTR debug dumps)
* pmset: `hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1` (battery: `lowpowermode 1 lessbright 1 displaysleep 5`)

## Observed Behavior

* Package C10 (`PC10`) now reaches `98%` to `99%` during Deep Idle sleep with `Dark Wake Count: 0` and clean wakes (`AppleIntelFramebuffer` wake ~467-476 ms), including immediate sleep/wake from active Discord video calls once `-noDC9` and `-wex-noccs` were removed.
* `-s0ixd3 -s0ixd3sleep`: leaves driverless `00:04.0` (`8086:461d` DPTF) and `00:08.0` (`8086:464f` GNA0) in `D0` while awake, transitioning them to `D3hot` only during sleep (`d3Enter` / `d3Exit`).
* `-s0ixrtwpm`: manages RTL8822CE DBI `0x0719` (`CLKREQ_SW_EN | L1_SW_EN`, `CLKREQ_N_PAD`) and PCI-PM D3 around sleep/wake without touching `AirPort_RTW88.kext`; Wi-Fi comes right back on wake (`at sleep action D3 (0x000b), at wake action D3 (0x000b)`).
* `DeepIdleInputWake` arms keyboard (`PS/2 IRQ 1`) and trackpad (`TPD0 GPIO pin 6 / IRQ 14`), while `-s0ixecwake` + `-s0ixecfilter` handle EC GPE `0x6e` wake cleanly.
* Do NOT add `-s0ixacnortc` on this HP BIOS (F.22): blocking RTC alarms during S0ix causes CMOS Checksum Reset (502) and counterfeit battery warnings on reboot.
* Remaining blocker: PCH `SLP_S0` counter still stays `0 us` because `SPB` (PCIe controller B, root port `00:1c.0` -> `01:00.0`) remains powered at halt despite `PC10 = 98-99%`.

## CPU Power & 400 MHz Charging Drops

Firmware leaves `CFG Lock = 1` (handled via `AppleXcpmCfgLock`) and locks `MSR 0x1FC` (`0x00FC005B`). Under heavy multitasking while fast-charging, the EC can assert `PROCHOT` (`MSR 0x19C` `Power Limitation = 1`) and drop CPU frequency to 400 MHz (`~7W`) briefly.

Mitigation with `VoltageShift` (`Post-Install/VoltageShift/apply_power.sh`):
* Sets `PL1=20W PL2=30W` with turbo on AC, or `PL1=12W PL2=18W` with turbo off in Low Power Mode.
* With clear airflow and battery past peak fast-charge current, sustained 4-core loads hold `~2.8 GHz` (`12.69W` pkg, `76 C`) without hitting 400 MHz.
