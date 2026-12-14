# Sleep, Deep Idle (S0ix) & Thermal Management

HP 14s-dq5xxx uses Modern Standby (S0ix) in firmware with no legacy S3 support.

## Sleep / Wake Setup

* ACPI: `SSDT-DEEPIDLE.aml` (enables `LPS0` / `_GPE` `LXEN` on Darwin)
* Kexts: `S0ixStandby.kext` (0.9.2), `DeepIdleInputWake.kext` (1.1.1), `HibernationFixup.kext` (1.5.4)
* Boot-args: `-s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -s0ixecwake -nodisplaysleepDC6 -noDC9 dc6config=0 -wex-d13-sleep-wells`
* pmset: `hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1` (battery: `lowpowermode 1 lessbright 1 displaysleep 5`)

## Observed Behavior

* Lid close sleep and lid open wake (`EC GPE 0x6e` via `-s0ixecwake`) take `0.609s` to `0.682s` (`Wake from Deep Idle [CDNVA] : due to /Lid Open`).
* `DeepIdleInputWake` arms keyboard (`PS/2 IRQ 1`) and trackpad (`TPD0 GPIO pin 6 / IRQ 14`).
* `XHCI` USB and `AirPort_RTW88` (`quiesceForSystemSleep`) power down during sleep; disabling `darkwakes`/`powernap`/`tcpkeepalive` stops hourly background wakes.
* Trade-off: `PC10` and `SLP_S0` stay at `0` because `-nodisplaysleepDC6 -noDC9` keeps display power gating off (`EL-null` panic workaround without DMC firmware) and platform blockers (`SPI/eSPI`, `SPB`, `CSE`) remain active. Use sleep for short breaks and shut down for overnight storage on battery.

## CPU Power & 400 MHz Charging Drops

Firmware leaves `CFG Lock = 1` (handled via `AppleXcpmCfgLock`) and locks `MSR 0x1FC` (`0x00FC005B`). Under heavy multitasking while fast-charging, the EC can assert `PROCHOT` (`MSR 0x19C` `Power Limitation = 1`) and drop CPU frequency to 400 MHz (`~7W`) briefly.

Mitigation with `VoltageShift` (`Post-Install/VoltageShift/apply_power.sh`):
* Sets `PL1=20W PL2=30W` with turbo on AC, or `PL1=12W PL2=18W` with turbo off in Low Power Mode.
* With clear airflow and battery past peak fast-charge current, sustained 4-core loads hold `~2.8 GHz` (`12.69W` pkg, `76 C`) without hitting 400 MHz.
