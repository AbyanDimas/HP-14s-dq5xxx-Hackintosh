#!/usr/bin/env python3
"""Validate OpenCore EFI structure, plist syntax, SMBIOS sanitization, and boot-args."""

from pathlib import Path
import plistlib
import re
import struct
import sys

MACHO_MAGICS = {
    b"\xcf\xfa\xed\xfe",  # MH_MAGIC_64 (LE)
    b"\xfe\xed\xfa\xcf",  # MH_MAGIC_64 (BE)
    b"\xbe\xba\xfe\xca",  # FAT_MAGIC
    b"\xca\xfe\xba\xbe",  # FAT_MAGIC (BE)
}

SENSITIVE_PATTERNS = [
    re.compile(r"salmaaulia", re.IGNORECASE),
    re.compile(r"1c:ce:51:00:56:6[ab]", re.IGNORECASE),
]


def verify_config(repo_root: Path) -> None:
    oc_dir = repo_root / "EFI" / "OC"
    cfg_path = oc_dir / "config.plist"
    if not cfg_path.is_file():
        raise AssertionError(f"Missing {cfg_path}")

    with cfg_path.open("rb") as f:
        cfg = plistlib.load(f)

    # Ensure all kext Info.plists in EFI/OC/Kexts parse cleanly.
    for plist_file in sorted((oc_dir / "Kexts").rglob("Info.plist")):
        with plist_file.open("rb") as f:
            plistlib.load(f)

    # Ensure PlatformInfo sensitive identifiers stay cleared.
    generic = cfg["PlatformInfo"]["Generic"]
    for key in ("MLB", "SystemSerialNumber", "SystemUUID"):
        val = generic.get(key, "")
        if val != "":
            raise AssertionError(f"PlatformInfo.Generic.{key} is non-empty")
    rom = generic.get("ROM", b"")
    if rom not in (b"", b"\x00" * 6):
        raise AssertionError("PlatformInfo.Generic.ROM is non-zero")

    # Safety check on known-bad boot-args for HP 14s-dq5xxx.
    nvram_uuid = "7C436110-AB2A-4BBB-A880-FE41995C9F82"
    boot_args = cfg["NVRAM"]["Add"][nvram_uuid].get("boot-args", "").split()
    if "-s0ixacnortc" in boot_args:
        raise AssertionError("Forbidden boot-arg -s0ixacnortc found in config.plist")

    # Verify enabled ACPI tables exist and start with valid AML signature.
    for entry in cfg["ACPI"]["Add"]:
        if not entry.get("Enabled"):
            continue
        aml_path = oc_dir / "ACPI" / entry["Path"]
        if not aml_path.is_file():
            raise AssertionError(f"Missing enabled ACPI table: {aml_path}")
        hdr = aml_path.read_bytes()[:8]
        if len(hdr) < 8 or hdr[:4] not in (b"SSDT", b"DSDT"):
            raise AssertionError(f"Invalid AML header in {aml_path}")
        (length,) = struct.unpack_from("<I", hdr, 4)
        if length != aml_path.stat().st_size:
            raise AssertionError(f"Length mismatch in {aml_path}: {length} vs {aml_path.stat().st_size}")

    # Verify enabled kext bundles, plists, and Mach-O executables.
    for entry in cfg["Kernel"]["Add"]:
        if not entry.get("Enabled"):
            continue
        bundle = oc_dir / "Kexts" / entry["BundlePath"]
        if not bundle.is_dir():
            raise AssertionError(f"Missing enabled kext bundle: {bundle}")
        plist_p = bundle / entry["PlistPath"]
        if not plist_p.is_file():
            raise AssertionError(f"Missing kext Info.plist: {plist_p}")
        exec_rel = entry.get("ExecutablePath", "")
        if exec_rel:
            exec_p = bundle / exec_rel
            if not exec_p.is_file():
                raise AssertionError(f"Missing kext executable: {exec_p}")
            if exec_p.read_bytes()[:4] not in MACHO_MAGICS:
                raise AssertionError(f"Invalid Mach-O header: {exec_p}")


def scan_sensitive_text(repo_root: Path) -> None:
    for ext in ("*.md", "*.plist", "*.dsl", "*.sh", "*.py", "*.yml", "*.yaml"):
        for path in repo_root.rglob(ext):
            if ".git" in path.parts or ".github/scripts/verify_efi.py" in path.as_posix():
                continue
            try:
                text = path.read_text(encoding="utf-8", errors="ignore")
            except OSError:
                continue
            for pat in SENSITIVE_PATTERNS:
                if pat.search(text):
                    raise AssertionError(f"Sensitive string matched {pat.pattern} in {path}")


def main() -> int:
    root = Path(__file__).resolve().parents[2]
    verify_config(root)
    scan_sensitive_text(root)
    print("EFI validation, SMBIOS sanitization, and sensitive-data checks passed.")
    return 0


if __name__ == "__main__":
    sys.exit(main())
