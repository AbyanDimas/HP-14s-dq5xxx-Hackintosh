#!/bin/bash
if ! /usr/sbin/kextstat -b com.sicreative.VoltageShift | /usr/bin/grep -q com.sicreative.VoltageShift; then
    /sbin/kextload "/Library/Application Support/VoltageShift/VoltageShift.kext"
fi

VS="/Library/Application Support/VoltageShift/voltageshift"
LPM=$(/usr/bin/pmset -g | /usr/bin/awk "/lowpowermode/{print \$2}")

# Disable BD PROCHOT (MSR 0x1FC bit 0) to prevent EC/charger thermal spikes from locking CPU at 400 MHz.
"$VS" write 0x1fc 0x00fc005a >/dev/null 2>&1

if [ "$LPM" = "1" ]; then
    "$VS" turbo 0
    "$VS" power 12 18
else
    "$VS" turbo 1
    "$VS" power 20 30
fi
