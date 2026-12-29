# HP14SAudioTapFix

Minimal Lilu plugin (local.hp14s.HP14SAudioTapFix, 1.0.0) that keeps AppleHDA's virtual loopback tap stream (IOAudioStreamTap = 1) aligned to 48 kHz alongside TGLDmic, avoiding 44.1 / 48 kHz VoiceProcessorV3 overloads during calls.

## How it works

On macOS Sonoma, AppleHDAEngine::publishAvailableFormatsForVirtualStream adds 44100 Hz before 48000 Hz on the virtual tap stream. HP14SAudioTapFix hooks publishAvailableFormatsForVirtualStream and IOAudioStream::addAvailableFormat on matching thread and stream, dropping 44100 Hz when 48000 Hz is present (and replaying buffered 44100 Hz entries if 48000 Hz is never seen).

Boot-args:
- -hp14saudiotapoff: disable plugin
- -hp14saudiotapkeep44: keep 44.1 kHz appended after 48 kHz instead of dropping it

## Implementation note

AppleHDAEngine::publishAvailableFormatsForVirtualStream returns IOReturn (uint32_t, 0 = success). The hook must return the original uint32_t value; returning void left garbage in %eax and triggered AppleHDAEngine assertion line 7600, dropping the virtual tap stream.

## Files in this folder

- AudioTapPolicy.hpp: state machine (kMaxBuffered = 8) buffering 44100 Hz entries and replaying them only when -hp14saudiotapkeep44 is set or no 48000 Hz format was seen
- HP14SAudioTapFix.cpp: Lilu plugin hooks on AppleHDAEngine::publishAvailableFormatsForVirtualStream and IOAudioStream::addAvailableFormat
- Info.plist: bundle ID local.hp14s.HP14SAudioTapFix (1.0.0), depends on as.vit9696.Lilu 1.4.7, OSBundleRequired Root
- kmod_info.c: explicit kmod_info declaration
- test_tap_filter.cpp: standalone host unit tests for AudioTapPolicy

## Status (2026-12-28)

- Promoted to internal EFI disk0s1 at Kernel->Add[21] (after AppleALC.kext), MinKernel 23.0.0.
- Binary SHA-256: 594b25d53dac93893d46f5332aed4ee6b0fd0ba4e99f3b57f6df4c3bd9c4e451
- Info.plist SHA-256: 5985f6e6cb1eddd3b6fb16f8a1cd865313fd90bd0d5ee3acaf036b8f805a72ef
- USB boot #2: ret=0x0, AppleHDAEngine line 7600 gone, tap stream ID=1 exposes 48000 Hz only (10ch/2ch/1ch), speaker stream ID=0 keeps 44.1/48 kHz, and 5s VoiceProcessingIO overloads fell from 147-371 to 0.
- Loaded on internal EFI boot (2026-12-28 15:51). Live WhatsApp call check on internal EFI still pending normal use.
- Host test:

```sh
clang++ -std=c++17 -O2 -Wall -Wextra -Werror -fsanitize=address,undefined test_tap_filter.cpp -o /tmp/atf_test && /tmp/atf_test
```
