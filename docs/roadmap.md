# Open Items and Known Issues (as of v4.4.0)

Completed items from earlier roadmaps (now live on internal EFI disk0s1):
- EC fan metadata and secondary thermal sensor: solved via HP14SSMC 1.1.3 (F0ID/F0Md/F0Mn/F0Mx/F0Tg, TA0P, TS0P, WMI telemetry).
- Standalone VP9/VP8 and AV1 hardware VideoToolbox decode: solved via XeVPx 1.2.2 and XeAV1 1.0.5.
- APFS decmpfs error 94 / SIGBUS crashes: solved via PageGuard in BlueToolFixup 2.7.3-apfs1, XeDRMFix 1.1.2, and HPCamFix 1.2.2.
- Lilu 4096 B trampoline exhaustion blocking AppleALC: solved via Lilu 1.7.3 (16384 B).
- Wi-Fi roaming/hidden-SSID/TX drops: solved via AirPortRTW 1.3.1b5-hp14s.8 + rtwcc=ID + -rtwnoawdlhop.
- SMCProcessor RAPL 0.00 W flicker: solved via SMCProcessor 1.3.9.
- TGLDmic CSME/HECI 00:16.0 hardening and shutdown cleanup: solved via TGLDmic 0.5.6 + TGLDmic.driver 0.5.6.
- AppleHDA virtual tap 44.1/48 kHz call overload: fixed via HP14SAudioTapFix 1.0.0 (loaded on internal EFI disk0s1).
- VP8 keyframe probabilities, 128-byte pitch align, and IOObjectRelease lifetime in /Library/GPUBundles/{XeAV1,XeVPx}.bundle: installed 2026-12-25.
- AppleIntelTGLGraphicsVADriver 16.0.32 IGAccelSharedUserClient leaks: fixed via VALeakFix (docs/drafts/vadriver-leak-fix.md), installed 2026-12-29.

Remaining open / untested items:
- S0ix PCH SLP_S0 residency: PC10 hits 99%, but SLP_S0 stays 0 us because SPB (00:1c.0 -> RTL8822CE 01:00.0) stays powered at halt.
- Boot chime: silent on both USB and internal EFI despite valid AudioDxe.efi, boot MP3, and no StartupMute (OpenCore.efi is RELEASE build; DEBUG OCAU: trace not captured).
- BlueToolFixup 2026-12-25 additions (UVC 0xEF exclusion, Sonoma SCO clamps, opt-in -btlfxwbs): verified on USB OPENCORE only, not yet promoted to internal EFI disk0s1.
- RealtekBluetoothFirmware upstream PR #4 (v1.0.3 rebase): fork CI passing, awaiting maintainer review/merge; internal EFI remains on v1.1.0-hp14s.
- Cold CLI VideoToolbox before Metal loads returns -12906 on XeAV1 attempt 0 and on XeVPx until Metal loads XeVPxLdr (GUI apps load Metal first).
- Minor AV1 Gen12 deblocking luma edge deltas when lf != 0 (chroma U/V bit-exact); YouTube AV1 4x2 tile corruption report and long-duration sleep/wake + browser usage after VALeakFix remain worth monitoring.
- Live WhatsApp call re-test on internal EFI with HP14SAudioTapFix 1.0.0.
- Hidden 2.4 GHz Wi-Fi live join: hidden 5 GHz join is live-verified on .8; hidden 2.4 GHz uses the same 22-channel active scan path but has not been live-tested yet.
- AirPortRTW minor items: awdl_hops_performed = 1 (vs blocked = 11189, TX_STALL_AWDL = 0) during boot init; first hidden-SSID click while connected returns cache before the ~3.5 s directed scan finishes (second click connects); OWE (00-0F-AC:18) is detected as unsupported by Sonoma IO80211FamilyLegacy; AirDrop/Continuity full AWDL requires hops enabled; tests/check_scan_rekey.py mock fixture still lacks _awdlHopsDisabled.
- Physical hardware tests pending: SD card slot (no card), USB-C peripheral testing, standalone physical Fn scancode check with LogScanCodes = 1 (if ever desired).
- Low priority: external HDMI audio output (paused in [docs/drafts/hdmi-audio.md](drafts/hdmi-audio.md)), HP F6 mute LED and F1/F4/F12 keys, native Photo Booth/FaceTime ANE-only effects (CVM-H13/14/15 .hwx), battery replacement (currently Service Recommended, ~2427/3620 mAh, 62 cycles).
