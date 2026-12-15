#!/usr/bin/env bash
# Compute/CAT-fault & out-of-order dispatch fixes for AppleIntelTGLGraphicsMTLDriver 16.0.32
# (WhateverXe-Graphics 0.4.4 / 0.4.6), upstreamed from b00t0x/WhateverXe#331 & rodgod-rr/WhateverXe-Graphics:
#   1. btprefetch (0x39048): zero Binding Table Entry Count (31 -> 0) to prevent stale descriptor CAT faults
#   2. sba3d + sbainval (Wa_1607854226): emit compute STATE_BASE_ADDRESS in 3D mode + PIPE_CONTROL state cache invalidation
#   3. wino16-sel (0x597fc): disable faulty fused Winograd fp16 variants while keeping fp32 fused Winograd
#   4. Info.plist: MPSIntelOutOfOrderDispatchEnable = 0 (serial PIPE_CONTROL + DC flush per MPS compute walker)
# Preserves any @loader_path/{XeAV1Ldr,XeVPxLdr} load commands and re-signs with SIGN_IDENTITY (default: HP14S VP9 Software Signing).
set -euo pipefail

BUNDLE="${MTL_BUNDLE:-/Library/GPUBundles/AppleIntelTGLGraphicsMTLDriver.bundle}"
BIN="$BUNDLE/Contents/MacOS/AppleIntelTGLGraphicsMTLDriver"
PLIST="$BUNDLE/Contents/Info.plist"
BACKUP_DIR="/Library/HP14S-MTL-backup"
SIGN_IDENTITY="${SIGN_IDENTITY:-HP14S VP9 Software Signing}"
PLIST_KEY=":MPSIntelPluginFeatureList:MPSIntelOutOfOrderDispatchEnable"

if [ ! -f "$BIN" ] || [ ! -f "$PLIST" ]; then
    echo "Missing AppleIntelTGLGraphicsMTLDriver bundle at $BUNDLE" >&2
    exit 1
fi

case "${1:-status}" in
    status)
        python3 - "$BIN" "$PLIST" <<'PY'
import plistlib, sys
data = open(sys.argv[1], 'rb').read()
def hx(o, n): return data[o:o+n].hex()
bt = hx(0x39048, 10)
sba_a, sba_b, sba_j, sba_c = hx(0x378a5, 1), hx(0x3795f, 1), hx(0x38e26, 2), hx(0x38e28, 52)
wino = hx(0x597fc, 8)
ooo = plistlib.load(open(sys.argv[2], 'rb')).get('MPSIntelPluginFeatureList', {}).get('MPSIntelOutOfOrderDispatchEnable')
print("btprefetch :", "patched" if bt == "49bb0000ffffffff0000" else ("original" if bt == "49bb1f00ffffffff0000" else f"unknown({bt})"))
sba_new = "498b8424c8000000488b484848ba0402007aac1c100048891131d24889510848895110c7411802130469488340481ce93c000000"
sba_old = "498b8424c8000000488b48488b1566292500895108488b1554292500488911b90c00000048014848498b8424c8000000488b5048"
print("sba3d+inval:", "patched" if (sba_a+sba_b+sba_j == "10109090" and sba_c == sba_new) else ("original" if (sba_a+sba_b+sba_j == "02027470" and sba_c == sba_old) else "unknown"))
print("wino16-sel :", "patched" if wino == "cafeffffcafeffff" else ("original" if wino == "02ffffff33ffffff" else f"unknown({wino})"))
print("mps-ooo-off:", "patched (0)" if ooo == 0 else f"original ({ooo})")
PY
        ;;
    apply)
        [ "$(id -u)" -eq 0 ] || { echo "Run with sudo" >&2; exit 1; }
        mkdir -p "$BACKUP_DIR"
        if [ ! -f "$BACKUP_DIR/AppleIntelTGLGraphicsMTLDriver" ]; then
            cp -p "$BIN" "$BACKUP_DIR/AppleIntelTGLGraphicsMTLDriver"
            cp -p "$PLIST" "$BACKUP_DIR/Info.plist"
        fi
        TMP_BIN=$(mktemp /tmp/mtl_patch.XXXXXX)
        cp -p "$BIN" "$TMP_BIN"
        python3 - "$TMP_BIN" <<'PY'
import sys
path = sys.argv[1]
buf = bytearray(open(path, 'rb').read())

def patch_at(off, old_hex, new_hex, label):
    old_b = bytes.fromhex(old_hex)
    new_b = bytes.fromhex(new_hex)
    assert len(old_b) == len(new_b)
    cur = bytes(buf[off:off+len(old_b)])
    if cur == new_b:
        print(f"  {label}: already applied")
    elif cur == old_b:
        buf[off:off+len(old_b)] = new_b
        print(f"  {label}: patched")
    else:
        raise RuntimeError(f"{label}: unexpected bytes at 0x{off:x}: {cur.hex()}")

patch_at(0x39048, "49bb1f00ffffffff0000", "49bb0000ffffffff0000", "btprefetch")
patch_at(0x378a5, "02", "10", "sba3d_reset_template")
patch_at(0x3795f, "02", "10", "sba3d_init_template")
patch_at(0x38e26, "7470", "9090", "sba3d_skip_debug_branch")
patch_at(
    0x38e28,
    "498b8424c8000000488b48488b1566292500895108488b1554292500488911b90c00000048014848498b8424c8000000488b5048",
    "498b8424c8000000488b484848ba0402007aac1c100048891131d24889510848895110c7411802130469488340481ce93c000000",
    "sba3d+sbainval"
)
patch_at(0x597fc, "02ffffff33ffffff", "cafeffffcafeffff", "wino16-sel")

with open(path, 'wb') as f:
    f.write(buf)
PY
        chmod 755 "$TMP_BIN"
        chown root:wheel "$TMP_BIN"
        mv -f "$TMP_BIN" "$BIN"
        /usr/libexec/PlistBuddy -c "Set $PLIST_KEY 0" "$PLIST"
        KEYCHAIN_ARGS=()
        if [ -n "${SUDO_USER:-}" ]; then
            USER_KC=$(eval echo "~$SUDO_USER/Library/Keychains/login.keychain-db")
            [ -f "$USER_KC" ] && KEYCHAIN_ARGS=(--keychain "$USER_KC")
        fi
        codesign -f -s "$SIGN_IDENTITY" "${KEYCHAIN_ARGS[@]}" --deep --timestamp=none "$BUNDLE"
        codesign -vv --strict --deep "$BUNDLE"
        echo "Applied MTLDriver compute fixes cleanly."
        ;;
    remove)
        [ "$(id -u)" -eq 0 ] || { echo "Run with sudo" >&2; exit 1; }
        [ -f "$BACKUP_DIR/AppleIntelTGLGraphicsMTLDriver" ] || { echo "No backup in $BACKUP_DIR" >&2; exit 1; }
        cp -p "$BACKUP_DIR/AppleIntelTGLGraphicsMTLDriver" "$BIN"
        cp -p "$BACKUP_DIR/Info.plist" "$PLIST"
        KEYCHAIN_ARGS=()
        if [ -n "${SUDO_USER:-}" ]; then
            USER_KC=$(eval echo "~$SUDO_USER/Library/Keychains/login.keychain-db")
            [ -f "$USER_KC" ] && KEYCHAIN_ARGS=(--keychain "$USER_KC")
        fi
        codesign -f -s "$SIGN_IDENTITY" "${KEYCHAIN_ARGS[@]}" --deep --timestamp=none "$BUNDLE"
        codesign -vv --strict --deep "$BUNDLE"
        echo "Restored MTLDriver pre-compute-patch backup."
        ;;
    *)
        echo "Usage: $0 {status|apply|remove}" >&2
        exit 1
        ;;
esac
