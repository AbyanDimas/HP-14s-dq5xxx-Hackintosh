#!/usr/bin/env python3
"""Validate OpenCore EFI structure, plist syntax, kext ordering, SMBIOS sanitization, and Markdown links."""

import argparse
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

MD_LINK_RE = re.compile(r"!?\[[^\]]*\]\(([^)\s]+)(?:\s+\"[^\"]*\")?\)")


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

    # Safety check on known-bad boot-args for HP 14s-dq5xxx.
    nvram_uuid = "7C436110-AB2A-4BBB-A880-FE41995C9F82"
    boot_args = cfg["NVRAM"]["Add"][nvram_uuid].get("boot-args", "").split()
    if "-s0ixacnortc" in boot_args:
        raise AssertionError("Forbidden boot-arg -s0ixacnortc found in config.plist")

    # Verify ACPI tables exist, are unique, and have valid AML headers.
    seen_acpi = set()
    for entry in cfg["ACPI"]["Add"]:
        rel = entry["Path"]
        if rel in seen_acpi:
            raise AssertionError(f"Duplicate ACPI entry: {rel}")
        seen_acpi.add(rel)
        if not entry.get("Enabled"):
            continue
        aml_path = oc_dir / "ACPI" / rel
        if not aml_path.is_file():
            raise AssertionError(f"Missing enabled ACPI table: {aml_path}")
        hdr = aml_path.read_bytes()[:8]
        if len(hdr) < 8 or hdr[:4] not in (b"SSDT", b"DSDT"):
            raise AssertionError(f"Invalid AML header in {aml_path}")
        (length,) = struct.unpack_from("<I", hdr, 4)
        if length != aml_path.stat().st_size:
            raise AssertionError(f"Length mismatch in {aml_path}: {length} vs {aml_path.stat().st_size}")

    # Verify enabled kext bundles, ordering, uniqueness, plists, and Mach-O executables.
    seen_kexts = set()
    enabled_order = []
    for entry in cfg["Kernel"]["Add"]:
        bp = entry["BundlePath"]
        if bp in seen_kexts:
            raise AssertionError(f"Duplicate Kernel->Add entry: {bp}")
        seen_kexts.add(bp)
        if not entry.get("Enabled"):
            continue
        enabled_order.append(bp)
        bundle = oc_dir / "Kexts" / bp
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

    if not enabled_order or enabled_order[0] != "Lilu.kext":
        raise AssertionError(f"Lilu.kext must be first enabled kext, got {enabled_order[:3]}")

    if "AirPort_RTW88.kext" in enabled_order:
        blocked = {b.get("Identifier") for b in cfg["Kernel"].get("Block", []) if b.get("Enabled")}
        if "com.apple.iokit.IOSkywalkFamily" not in blocked:
            raise AssertionError("AirPort_RTW88.kext requires com.apple.iokit.IOSkywalkFamily in Kernel->Block")

    if "AMFIAnchor.kext" in enabled_order:
        anchor_idx = enabled_order.index("AMFIAnchor.kext")
        for idx, bp in enumerate(enabled_order):
            if bp != "AMFIAnchor.kext" and "Anchor" in bp and idx < anchor_idx:
                raise AssertionError(f"{bp} must load after AMFIAnchor.kext")


def verify_security(repo_root: Path) -> None:
    cfg_path = repo_root / "EFI" / "OC" / "config.plist"
    with cfg_path.open("rb") as f:
        cfg = plistlib.load(f)

    generic = cfg["PlatformInfo"]["Generic"]
    for key in ("MLB", "SystemSerialNumber", "SystemUUID"):
        if generic.get(key, "") != "":
            raise AssertionError(f"PlatformInfo.Generic.{key} is non-empty")
    if generic.get("ROM", b"") not in (b"", b"\x00" * 6):
        raise AssertionError("PlatformInfo.Generic.ROM is non-zero")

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


def verify_docs(repo_root: Path) -> None:
    for md_path in sorted(repo_root.rglob("*.md")):
        if ".git" in md_path.parts:
            continue
        in_fence = False
        for lineno, line in enumerate(md_path.read_text(encoding="utf-8").splitlines(), 1):
            stripped = line.lstrip()
            if stripped.startswith("```"):
                in_fence = not in_fence
                continue
            if in_fence:
                continue
            for match in MD_LINK_RE.finditer(line):
                target = match.group(1)
                if target.startswith(("http://", "https://", "mailto:", "file://", "#")):
                    continue
                rel = target.split("#", 1)[0]
                if not rel:
                    continue
                resolved = (md_path.parent / rel).resolve()
                if not resolved.exists():
                    raise AssertionError(f"Broken link {target} at {md_path}:{lineno}")


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--mode", choices=("all", "config", "security", "docs"), default="all")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[2]
    if args.mode in ("all", "config"):
        verify_config(root)
    if args.mode in ("all", "security"):
        verify_security(root)
    if args.mode in ("all", "docs"):
        verify_docs(root)
    print(f"Checks passed (mode={args.mode}).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
