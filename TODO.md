# TODO and Follow-up Items (HP 14s-dq5xxx)

## 1. Sleep / DarkWake Power Drain
- Observed (2026-12-15 overnight log):
  - Long sleep 06:12:54 -> 14:46:23 (~8h 33m): battery dropped 100% -> 72% (-28%).
  - pmset -g log recorded 13 DarkWake from Deep Idle [CDN] events due to RTC/Maintenance (07:38, 08:13, 08:46, 09:01, 09:13, 09:14, 10:15, 11:14, 11:16, 12:17, 13:18, 13:28, 14:19) despite TCPKeepAlive=disabled.
  - Short clamshell sleep without DarkWake (15:25:30 -> 15:55:03, ~30m) held 34% -> 34% (WakeTime: 0.776 sec).
- Next checks:
  - Inspect pmset -g, pmset -g sched, and pmset -g log | grep -B1 -A2 "Wake Requests" to find what keeps scheduling RTC/Maintenance wakes (powernap, proximitywake, ttyskeepawake, com.apple.acmd.alarm, or CSPNEvaluation).
  - Check ioreg -r -c S0ixStandby residency counters (PC10 vs SLP_S0).

## 2. Bluetooth Daemon Faults (ExcUserFault_bluetoothd) - fixed in 2.7.3-apfs1
- Earlier ExcUserFault_bluetoothd-2026-12-15-*.ips crashes came from APFS decmpfs error 94 / SIGBUS on compressed /usr/sbin/bluetoothd pages (acidanthera/bugtracker#2575). Fixed by BlueToolFixup 2.7.3-apfs1 PageGuard (see [docs/networking.md](docs/networking.md)).

## 3. Non-Debug EFI Check - done
- Confirmed on internal EFI boots: -xeav1dbg absent, DebugEnhancer.kext not loaded, Misc.Debug flags all off, and XeAV1Supported = Yes.

## 4. Video Codecs (XeVPx standalone migration - done in v1.2.0)
- Migrated AbyanDimas/XeVPx (renamed from XeVP9, v1.2.0) to standalone VTRegisterVideoDecoderWithInfo supporting VP9 (vp09) via Gen12 HCP and VP8 (vp08) via Gen12 MFX (XeVPx.bundle + XeVPxLdr + XeVPx.kext + .pkg installer + CI).
- Replaced the old V9 / desvio.py / G15VP9.conf detours in AppleIntelTGLGraphicsVADriver.bundle, removed -wex-vp9, and kept VP9SigningAnchor.kext for HP14S VP9 Software Signing across XeAV1, XeVPx, and AppleIntelTGLGraphicsMTLDriver.bundle.
