#!/bin/zsh
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "$0")" && pwd)"
echo "Applying HP 14s-dq5xxx post-install configuration from: $SCRIPT_DIR"

# 1. VoltageShift Power Policy (requires VoltageShift.kext + voltageshift CLI already in /Library/Application Support/VoltageShift)
if [ -d "/Library/Application Support/VoltageShift" ]; then
    sudo cp -f "$SCRIPT_DIR/VoltageShift/apply_power.sh" "/Library/Application Support/VoltageShift/apply_power.sh"
    sudo chown root:wheel "/Library/Application Support/VoltageShift/apply_power.sh"
    sudo chmod +x "/Library/Application Support/VoltageShift/apply_power.sh"

    HW_UUID="$(ioreg -rd1 -c IOPlatformExpertDevice | awk -F'\"' '/IOPlatformUUID/{print $4}')"
    TMP_PLIST="$(mktemp)"
    sed "s/&lt;YOUR-HARDWARE-UUID&gt;/${HW_UUID}/g; s/<YOUR-HARDWARE-UUID>/${HW_UUID}/g" \
        "$SCRIPT_DIR/VoltageShift/com.hp14s.voltageshift.power.plist" > "$TMP_PLIST"
    sudo cp -f "$TMP_PLIST" /Library/LaunchDaemons/com.hp14s.voltageshift.power.plist
    rm -f "$TMP_PLIST"
    sudo chown root:wheel /Library/LaunchDaemons/com.hp14s.voltageshift.power.plist
    sudo chmod 644 /Library/LaunchDaemons/com.hp14s.voltageshift.power.plist
    sudo launchctl bootout system /Library/LaunchDaemons/com.hp14s.voltageshift.power.plist 2>/dev/null || true
    sudo launchctl bootstrap system /Library/LaunchDaemons/com.hp14s.voltageshift.power.plist
fi

# 2. pmset sleep settings (S0ix + instant lid wake without DarkWake loop)
sudo pmset -a hibernatemode 0 standby 0 darkwakes 0 tcpkeepalive 0 powernap 0 proximitywake 0 ttyskeepawake 0 disksleep 1 displaysleep 0
sudo pmset -b lowpowermode 1 lessbright 1 displaysleep 5

echo "Done. Re-install WhateverXe-Graphics.pkg if /Library/Extensions or /Library/GPUBundles was wiped by a macOS update."
