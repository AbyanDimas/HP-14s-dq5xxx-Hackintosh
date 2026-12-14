# Sleep, Deep Idle (`S0ixStandby`), Wake & Thermal Management

## 1. Sleep / Wake Architecture

HP 14s-dq5xxx (Alder Lake) uses Modern Standby (`S0ix` / Deep Idle) in firmware instead of legacy S3.

### 1.1 Active Sleep & Wake Stack
- **ACPI:** `SSDT-DEEPIDLE.aml` (enables `LPS0` `_DSM` Deep Idle evaluation + `_GPE` `LXEN` on Darwin)
- **Kexts:**
  - `S0ixStandby.kext` (`0.9.2`, `com.labrouss.S0ixStandby`)
  - `DeepIdleInputWake.kext` (`1.1.1`, `com.agostino64.DeepIdleInputWake`)
  - `HibernationFixup.kext` (`1.5.4`)
- **Active `boot-args`:**
  - `-s0ixhdapm s0ixhdapg=0 -s0ixl12 -s0ixclkpm -s0ixecwake`
  - `-nodisplaysleepDC6 -noDC9 dc6config=0` (required for GPU stability)
  - `-wex-d13-sleep-wells`
- **Active `pmset` policy:**
  - `hibernatemode 0`, `standby 0`, `darkwakes 0`, `tcpkeepalive 0`, `powernap 0`, `proximitywake 0`, `ttyskeepawake 0`, `disksleep 1`
  - Battery: `lowpowermode 1`, `lessbright 1`, `displaysleep 5`

### 1.2 Verified Sleep/Wake Telemetry (`pmset -g log` & `ioreg`)
- **Clamshell sleep & lid-open wake:**
  - `Wake from Deep Idle [CDNVA] : due to /Lid Open`
  - Measured `WakeTime`: **`0.609s` – `0.682s`** (EC GPE `0x6e` via `-s0ixecwake`)
- **`DeepIdleInputWake`:** Keyboard (`PS/2, IRQ 1`) and Trackpad (`TPD0, GPIO pin 6 / IRQ 14`) wake armed and functional.
- **Subsystem gating:** `XHCI` USB gated during sleep; `AirPort_RTW88` runs `quiesceForSystemSleep()` (`PM_STATE = "off"`) -> `restoreAfterSystemWake()` (`PM_STATE = "on"`).
- **DarkWake suppression:** `darkwakes 0` + `tcpkeepalive 0` + `powernap 0` eliminates periodic hourly network wakes.

### 1.3 Current S0ix Battery-Drain Caveat (`PC10 / SLP_S0 = 0`)
While fast lid sleep/wake (`~0.6s`) works reliably with zero kernel panics, deep hardware package-C10 / `SLP_S0` residency remains **0%** (`display DC5->DC6 +0`, `PC2..PC10 = 0%`, `SLP_S0 = 0 us`) because:
1. `-nodisplaysleepDC6 -noDC9 dc6config=0` keeps display DC6/DC9 disabled to prevent `EL-null` panics on Alder Lake without DMC firmware.
2. Platform blockers (`SPI/eSPI`, `SPB`, `CSE`) remain un-gated by firmware/macOS.

**Practical recommendation:** Sleep works cleanly for short breaks (minutes to ~1 hour). For overnight or multi-hour unpowered storage, **shut down** macOS instead of leaving it suspended on battery.

---

## 2. CPU Power Management & `400 MHz` Charging Throttle Investigation

### 2.1 XCPM Setup
- `SSDT-PLUG-ALT.aml` + `Kernel -> Quirks -> AppleXcpmCfgLock = True` (`CFG Lock = 1` in BIOS `F.22`).
- `CpuTopologyRebuild.kext` (`2.0.2`) + `CpuTscSync.kext` (`1.1.2`) handle heterogeneous Alder Lake `2P + 4E` (`6 cores / 8 threads`).
- P-states scale cleanly from `400 MHz` up to `4400 MHz`.

### 2.2 Why CPU Can Drop to `400 MHz` While Charging Under Heavy Load
- **Root cause verified via MSR inspection:**
  - Firmware locks `MSR 0x1FC` (BD PROCHOT register reads `0x00FC005B` with lock bit set by BIOS/EC, so software writes to bit 0 such as `0x00fc005a` cannot unlock firmware lock).
  - Under combined fast-charging current + high multitasking load, the HP Embedded Controller asserts `PROCHOT` / `MSR 0x19C` (`Power Limitation = 1`), throttling package power to `~7W` (`400 MHz`) briefly until temperature/charger dissipation drops.
- **Mitigation via `VoltageShift` (`apply_power.sh`):**
  - `Post-Install/VoltageShift/apply_power.sh` sets sustained `PL1 = 20W / PL2 = 30W` on AC (or `12W / 18W` with `turbo 0` in Low Power Mode).
  - Sustained 4-core load tests under `PL1 = 20W / PL2 = 30W` hold **`2.8 GHz`** (`pkg 12.69W`, `~76°C`) without dropping to `400 MHz` once past peak fast-charging heat or with clear bottom airflow.
