# Networking and Bluetooth (RTL8822CE)

Hardware:
- Wi-Fi: Realtek RTL8822CE PCIe (01:00.0, 10ec:c822, subsys 103c:85f7)
- Bluetooth: Realtek USB radio (0bda:b00c on HS10)

Current production stack on v4.4.0 (macOS Sonoma 14.8.9 / 23J631):
- Wi-Fi active: [AirPortRTW 1.3.1b5-hp14s.8](https://github.com/AbyanDimas/AirPort-RTW/releases/tag/v1.3.1b5-hp14s.8) (SHA-256 a103f681f3a2f77146d6beae3517d2894c3adfa1ebdaa2b3b358f2525a2e21eb, Info.plist f51b713aad55bc2b8c87d00384fedeea8680b96973fdb9893b10d90eeb05870b)
- Wi-Fi rollback (disabled): AirPort_RTW88 2.0.0 from [AbyanDimas/Realtek-AirPort-Family](https://github.com/AbyanDimas/Realtek-AirPort-Family/releases/tag/v2.0.0-hp14s) (kept with Enabled = False for 1-toggle fallback)
- Legacy fallback (disabled): RealtekRTL8822C 0.0.6
- Bluetooth firmware: RealtekBluetoothFirmware 1.0.0 (Nguyen12345tt fork, com.realtek.RealtekBluetoothFirmware, SHA-256 ca4cd724c60dfe719c21651651be0ea9b784bf72ec2385bfb19116638d09118c)
- Bluetooth HCI patcher: [RealtekBTPatcher 1.1.0](https://github.com/AbyanDimas/RealtekBluetoothFirmware/releases/tag/v1.1.0-hp14s) (SHA-256 0b55b2e50fc833ab3d7d8c90f451db9b4c27de21dc3080524e99d84509ee1413)
- Bluetooth userspace patcher: [BlueToolFixup 2.7.3-apfs1](https://github.com/AbyanDimas/BrcmPatchRAM/releases/tag/v2.7.3-apfs1) (SHA-256 4836cd166e62776e40d33896791a054b084b43040b5f7932cbbb296d73dd10d3)

## OpenCore load order on Sonoma

Kernel -> Block disables Apple stock com.apple.iokit.IOSkywalkFamily. Kernel -> Add loads in order:
1. IOSkywalkFamily.kext (1.0)
2. IO80211FamilyLegacy.kext (1200.12.2b1)
3. AirPort_RTW88.kext (2.0.0, disabled)
4. AirPortRTW.kext (1.3.1, MinKernel 23.0.0, enabled)

For Bluetooth:
1. BlueToolFixup.kext (2.7.3-apfs1, after Lilu)
2. RealtekBluetoothFirmware.kext (1.0.0)
3. RealtekBTPatcher.kext (1.1.0, MinKernel 21.0.0)

Active networking boot-args:
rtwcc=ID -rtwnoawdlhop -btlfxboardid -btlfxallowanyaddr

## AirPortRTW 1.3.1b5-hp14s.8 changes and root causes

Built from fork [AbyanDimas/AirPort-RTW](https://github.com/AbyanDimas/AirPort-RTW) branch hp14s-1.3.1b5 (upstream JoMei9019-real/AirPort-RTW 1.3.1-beta.5). Major changes over AirPort_RTW88 2.0.0 and upstream beta 5:

- Dynamic regulatory domain (hp14s.3, RTW88Regd.hpp): supports WW, FCC, ETSI-EU, ETSI-APAC (including ID/SG/MY/AU/KR/TW/CN), and MKK (JP) via rtwcc=XX and COUNTRY_CODE requests. For ID: 2.4 GHz ch 1-13 active (14 disabled), 5 GHz UNII-1 (36-48) and UNII-3 (149-165) active, DFS UNII-2A/2C (52-64, 100-144) passive with NO_IR. Also reports 40/80 MHz and DFS flags accurately in HW_SUPPORTED_CHANNELS.
- Extended authentication (hp14s.3, RTW88Enterprise.hpp): handles WPA2-PSK mixed CCMP+TKIP and FT-PSK paired AKM, WPA2-Enterprise TKIP group / mixed CCMP+TKIP / MFPC / paired FT-802.1X or SHA256-802.1X (still rejects MFPR=1 and pure-TKIP pairwise). Detects OWE (00-0F-AC:18) honestly and returns kIOReturnUnsupported with STA_ASSOC_STATUS owe-detected-unsupported since Sonoma IO80211FamilyLegacy lacks full OWE join.
- Live RX-SNR noise estimation for RTL8822B/C with drv_info bounds checks.
- Strong 5 GHz scan skip & AWDL/Action fixes (hp14s.4): skips 8-second background roam scans while connected on 5 GHz at RSSI >= -65 dBm (previously caused 8.05 s Apple TV stalls), guards AWDL channel restore when -rtwnoawdlhop is active (fixes false kIOReturnBusy logs), and filters Block Ack category 3 frames out of handleRoamingAction.
- 802.11v BTM 5-to-2.4 GHz downgrade rejection (hp14s.5): dual-band routers sending BTM mode 7 (Disassociation Imminent) from 5 GHz ch 149 (-54 dBm) to 2.4 GHz ch 4 (-50 dBm) caused 5.1 s offline drops. selectBtmTarget and btmTick now reject non-5 GHz candidates while on 5 GHz with RSSI >= -65 dBm (5-to-5 GHz roams and weak 5 GHz fallback below -65 dBm remain allowed).
- Channel-width validation, constant-time EAPOL MIC, coex telemetry (hp14s.6, RTW88ChanWidth.hpp): validates HT40/VHT80 centers against IEEE 802.11-2020 (rejects invalid ch 165 off-band center 155 and truncated IEs), refreshes chandef from AssocRsp safely, uses XOR-accumulate MIC comparison, rate-limits unsupported VIF selector logs (e.g. 155), and publishes COEX_* and CHAN_WIDTH_MHZ properties.
- Upload TX ring/queue tuning (hp14s.7): Sonoma IO80211FamilyLegacy bypasses outputStart() (TX_START_CALLS=0), feeding IOOutputQueue directly. With RTK_BEQ_TX_DESC_NUM=256 (255 usable slots), stopping at avail < 96 left 38% of the ring unused. Lowered kRTW88TxStallAvail 96 -> 32, kRTW88TxResumeAvail 128 -> 64 (keeps 32-descriptor hysteresis), and raised kRTW88TxQueueCapacity 1024 -> 2048. Drops per 100k packets fell 62.3% (5,166 -> 1,947) with zero leaks.
- Idle AWDL hop suppression: -rtwnoawdlhop prevents unnecessary 220 ms off-channel sweeps when no AWDL peers exist (dropped idle TX_QUEUE_DROPS from 16 to 0).
- Connected hidden-SSID directed scan (hp14s.8): when connected, three layers previously blocked directed scans (handleSCAN_REQ, SCAN_REQ_MULTIPLE, startScanInternal/txProbeRequest), returning 0 results in 0.4 ms and "The network could not be found." allowConnectedDirectedScan() now permits a single-SSID ACTIVE/NONE scan with a 3 s cooldown across active regulatory channels only (22 channels in ID, ~3.5 s, returning home + null-func between channels). Blank beacons from known hidden BSSs preserve the learned SSID across repeated beacons. First click while connected may still return cache before the ~3.5 s scan completes; the subsequent click connects cleanly.

### Redacted live verification excerpts (Wi-Fi)

Hidden 5 GHz join verification (USB boot with .8, 2026-12-24 12:54-12:58, SSID and BSSID redacted):
```text
connected directed scan from=single type=1 ssid_len=11 channels=22
RADIO_SCAN_SW_VISITED_2GHZ=13 RADIO_SCAN_SW_VISITED_5GHZ=9
RADIO_SCAN_CACHE_COUNT: 7 -> 8
scan blank SSID from known BSS <REDACTED> stype=0x80 beacon_named=0; kept known SSID
handleASSOCIATE wpa2-psk ssid_len=11 -> auth-response-ok -> assoc-response-ok (AID=4)
EAPOL M1->M2->M3->M4 (ACK) -> WPA2 connected! (ch 149, 20 MHz, RSSI -55 dBm)
TX_BE_POSTED=268173 == TX_BE_RECLAIMED=268173 (0 leak)
TX_QUEUE_CAPACITY=2048 TX_QUEUE_DROPS=5220 (1,947/100k vs .6 baseline 5,166/100k)
Ierrs=0 Oerrs=0 TX_RING_FULL=0 TX_DROP_DMA_MAP=0 TX_DROP_HCI=0 TX_DROP_ENCAP=0
```

Internal EFI boot 13:19 and post-wake with BT A2DP audio connected (13:26):
```text
status: active  REGD_ALPHA2="ID"  CHAN_WIDTH_MHZ=20
PEER_HT_SUPPORTED=Yes  PEER_VHT_SUPPORTED=Yes
COEX_EFUSE_ENABLED=Yes  COEX_BT_DISABLED=No  COEX_BT_LINK=Yes  COEX_MAINT_RUNS=201
TX_BE_POSTED=13272  TX_BE_RECLAIMED=13272  TX_QUEUE_DROPS=76 (no increase during wake)
TX_STALL_RING=0  TX_STALL_SCAN=0  TX_STALL_AWDL=0  TX_STALL_RECOVERIES=0
RX_ALLOC_DROPS=0  DMA_RX_SYNC_DROPS=0  ROAM_K_RESPONSE_TIMEOUT=0
awdl_hops_disabled=1  awdl_hops_blocked=11189  awdl_hops_performed=1
wake_generation=1  tx_drop_offline=270 (during 29s sleep radio-off window)
```

Note on 2.4 GHz vs 5 GHz: splitting SSIDs or staying on 5 GHz avoids 2.4 GHz interference with Bluetooth. Also note AirPortRTW keeps hardware eFuse btcoex enabled and runs rtw88_coex_maintenance_worker every 2 s while awake and not scanning.

## Bluetooth (0bda:b00c)

HS10 is mapped via USBMap.kext with -btlfxboardid -btlfxallowanyaddr and bluetoothExternalDongleFailed in NVRAM Delete. Firmware is rtl8822cu_fw.bin (v55650 c11110, matching linux-firmware HEAD; the reverted Feb 2026 0x0673 commit is intentionally not used).

### RealtekBTPatcher 1.1.0 fixes

- Changes static random address byte 0x6B (reserved 01b) to 0xEB (valid static random 11b per BT Core Spec Vol 6 Part B 1.3.2).
- Copies IOUSBHostCompletion on the stack instead of mutating caller memory in place.
- Filters interrupt pipe hooking strictly to Interrupt IN endpoints (bEndpointAddress & 0x80).
- Resets patcher state when the USB pipe pointer changes across sleep/wake or re-enumeration.
- Resets per-attempt LE gate on BT 4.2/5.0 LE Enhanced Connection Complete (subevent 0x0A).
- Checks 0x2016 return code before incrementing remoteReadSCount.
- Uses a 288-byte stack buffer for standard HCI events (heap fallback only above 288 B).
- Clamps rtbtidle to [250, 60000] ms (0 remains 0).
- Publishes live IORegistry telemetry (RealtekBTPatcherVersion, RandomAddrSet, RandomAddrValid, Resets, LeConnCount, DisconnCount, LeFeaturesRewritten, CancelFix, CancelInjected, IdleMs).

### BlueToolFixup 2.7.3-apfs1 (APFS PageGuard)

On macOS Sonoma 14.8.9, /usr/sbin/bluetoothd is APFS-compressed (UF_COMPRESSED). BlueToolFixup patches 7 pages in cs_validate_page including offset 0x1867c0 inside compressed chunk [0x184000, 0x188000). When memory pressure evicts a neighbour page (e.g. 0x185000) while the patched page stays resident, refaulting triggers apfs_announce_hash_mismatch / decmpfs error 94 and SIGBUS-crashes bluetoothd (acidanthera/bugtracker#2575).

PageGuard fixes this by tracking patched pages (32 slots), hooking _vnode_pagein (when vp && !upl) to pre-evict tracked neighbour pages in the same 64 KiB window outside IOLock, and restoring original bytes before revalidation in _cs_validate_page. Escape hatches: -btlfxnoevict, -btlfxnorevalidate.

Note: branch hp14s-2.7.3-apfs1 in [AbyanDimas/BrcmPatchRAM](https://github.com/AbyanDimas/BrcmPatchRAM/tree/hp14s-2.7.3-apfs1) contains 2.7.3-apfs1 on top of upstream eea2846 plus the 2026-12-25 additions (USB class 0xEF UVC exclusion, Sonoma SCO +0x102/+0xea underflow clamps, and opt-in -btlfxwbs). The 2026-12-25 build (ecc7a849...) was verified on USB OPENCORE only; internal EFI disk0s1 still runs the 2026-12-24 PageGuard-only build (4836cd16...) until promoted.

Note on RealtekBluetoothFirmware upstream PR: [PR #4](https://github.com/Nguyen12345tt/RealtekBluetoothFirmware/pull/4) ports the general fixes (0xEB MSB, LE 0x0A handling, 320-byte stack buffer, __atomic_* state, Interrupt IN + interface 0 filter, rtbtidle clamp, and standalone host unit/fuzz tests) onto upstream v1.0.3 (0319e7d). Fork CI run 52581066412 attempt 2 passed Xcode Debug/Release builds. Internal EFI disk0s1 stays on v1.1.0-hp14s (hp14s-btp-1.1.0) until tested/changed.

### Redacted live verification excerpts (Bluetooth)

50-cycle refault stress test across all 4 patched bluetoothd chunks (0x0ac000 x10, 0x184000 x20, 0x298000 x10, 0x778000 x10):
```text
BlueToolFixup PageGuardVersion="2.7.3-apfs1" PageGuardActive=Yes
PatchedPages=7 Evictions=4->56 EvictionErrors=0 Revalidations=0 RevalidationFailures=0
mincore transitions: 1111 -> 1011 -> 1111 (patched bytes intact: 0x1867c0 = 8x 90)
bluetoothd PID 159 unchanged; 0 hash_mismatch; 0 decmpfs error 94; 0 crashes
```

Internal EFI post-sleep with earbuds connected (HFP AVRCP A2DP GATT ACL, MAC redacted):
```text
State: On  Chipset: THIRD_PARTY_DONGLE  Firmware Version: v55650 c11110  Transport: USB
RealtekBTPatcherVersion="1.1.0"  RandomAddrValid=Yes  RandomAddrSet=1  Resets=3
CancelFix=Yes  DisconnCount=0  IdleMs=2000
bluetoothd PID 159 intact; audio I/O switched cleanly to earbuds and kept Built-in Output/Mic
```

Known benign log noise on third-party Realtek BT dongles: "Failed to read BT clock", "Failed to enable HW filtering for UUID 0xFEAA", and bluetoothd openGated camera probe denial (held exclusively by UVCAssistant).

## Historical note on AirPort_RTW88 2.0.0

If rolling back to disabled AirPort_RTW88 2.0.0, keep in mind it must be built against the paired rtw88-stable snapshot bundled in xnoah222/Realtek-AirPort-Family (not a newer mainline Linux tree such as 7.4-rc7, which compiles but fails to return scan results). Its patch lives at patches/hp14s-airport-rtw88.patch in AbyanDimas/Realtek-AirPort-Family.
