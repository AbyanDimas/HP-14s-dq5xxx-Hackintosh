#!/usr/bin/env bash
set -euo pipefail

INCLUDE_DEPS=0
TARGET_DIR=""

for arg in "$@"; do
    case "$arg" in
        --deps)
            INCLUDE_DEPS=1
            ;;
        -h|--help)
            echo "Usage: $0 [--deps] [target_dir]"
            echo "  --deps       Also clone MacKernelSDK, WhateverXe-Graphics, and VoltageShift"
            echo "  target_dir   Destination directory (default: \$HOME/hp14s-repos)"
            exit 0
            ;;
        -*)
            echo "Unknown option: $arg" >&2
            exit 1
            ;;
        *)
            if [ -n "$TARGET_DIR" ]; then
                echo "Only one target_dir is accepted" >&2
                exit 1
            fi
            TARGET_DIR="$arg"
            ;;
    esac
done

TARGET_DIR="${TARGET_DIR:-$HOME/hp14s-repos}"
mkdir -p "$TARGET_DIR"

clone_repo() {
    local branch="$1"
    local url="$2"
    local name
    name="$(basename "$url" .git)"
    local dest="$TARGET_DIR/$name"
    if [ -e "$dest" ]; then
        echo "SKIP $name (already exists at $dest; run git -C \"$dest\" status / pull manually)"
        return 0
    fi
    echo "CLONE $name ($branch) <- $url"
    git clone -b "$branch" "$url" "$dest"
}

# Own repos (6)
clone_repo dev  https://github.com/AbyanDimas/HP-14s-dq5xxx-Hackintosh.git
clone_repo main https://github.com/AbyanDimas/HP14SSMC.git
clone_repo main https://github.com/AbyanDimas/XeDRMFix.git
clone_repo main https://github.com/AbyanDimas/HPCamFix.git
clone_repo main https://github.com/AbyanDimas/XeAV1.git
clone_repo main https://github.com/AbyanDimas/XeVPx.git

# Forks (10)
clone_repo hp14s-1.3.1b5     https://github.com/AbyanDimas/AirPort-RTW.git
clone_repo main              https://github.com/AbyanDimas/Realtek-AirPort-Family.git
clone_repo hp14s-btp-1.1.0   https://github.com/AbyanDimas/RealtekBluetoothFirmware.git
clone_repo hp14s-2.7.3-apfs1 https://github.com/AbyanDimas/BrcmPatchRAM.git
clone_repo hp14s-1.7.3-16k   https://github.com/AbyanDimas/Lilu.git
clone_repo hp14s-0.9.0       https://github.com/AbyanDimas/WhateverXe.git
clone_repo master            https://github.com/AbyanDimas/VirtualSMC.git
clone_repo hp14s-0.10.22     https://github.com/AbyanDimas/S0ixStandby.git
clone_repo main              https://github.com/AbyanDimas/TGLDmic-Enhanced.git
clone_repo master            https://github.com/AbyanDimas/AppleALC.git

if [ "$INCLUDE_DEPS" -eq 1 ]; then
    clone_repo master https://github.com/acidanthera/MacKernelSDK.git
    clone_repo main   https://github.com/b00t0x/WhateverXe-Graphics.git
    clone_repo master https://github.com/sicreative/VoltageShift.git
fi

echo "Done. Repos are in: $TARGET_DIR"
