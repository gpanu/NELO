#!/usr/bin/env python3
"""Verify firmware <-> iOS app coherence, without Xcode.

Checks:
- Swift catalog identical to the firmware MESSAGES table (44/44:
  phrase, TFT lines, tier, condensed, block, level, smiley, 3D)
- Block ranges B0-B5 match the protocol
- BLE UUIDs in Swift match the firmware protocol document
- Advertised device name is NELO; legacy PANNEAU-AUDI is gone
- Protocol v1 command templates present in BLEProtocol.swift
- Info.plist required keys + display name NELO
- Xcode project: every referenced Swift file exists on disk,
  no orphan Swift file, bundle ids, scheme targets resolve
- No external dependencies (no Package.swift)

Firmware/protocol lookup order: --firmware/--protocol args,
NELO_FIRMWARE/NELO_PROTOCOL env vars, ../firmware and ../docs in
this repo, then the legacy panneau-audi tree (development fallback,
reported as a warning). Exit code is non-zero on any failure.
"""
import argparse
import os
import plistlib
import re
import sys
from pathlib import Path

IOS = Path(__file__).resolve().parent.parent
REPO = IOS.parent
LEGACY = Path.home() / "workspace/projets/panneau-audi"

failures = []
warnings = []


def check(name, condition, detail=""):
    print(("PASS " if condition else "FAIL ") + name
          + (f" — {detail}" if detail and not condition else ""))
    if not condition:
        failures.append(name)


def find_firmware(arg):
    if arg:
        return Path(arg), "argument"
    if os.environ.get("NELO_FIRMWARE"):
        return Path(os.environ["NELO_FIRMWARE"]), "env NELO_FIRMWARE"
    for base in (REPO / "firmware", REPO):
        if base.exists():
            for ino in sorted(base.rglob("*.ino")):
                if "MESSAGES" in ino.read_text(errors="ignore"):
                    return ino, "repo"
    legacy = LEGACY / "firmware/etape3-messages-smileys.ino"
    if legacy.exists():
        return legacy, "legacy fallback"
    return None, "not found"


def find_protocol(arg):
    if arg:
        return Path(arg), "argument"
    if os.environ.get("NELO_PROTOCOL"):
        return Path(os.environ["NELO_PROTOCOL"]), "env NELO_PROTOCOL"
    for base in (REPO / "docs", REPO / "firmware", REPO):
        if base.exists():
            for md in sorted(base.rglob("*.md")):
                if "50414E4E-0001" in md.read_text(errors="ignore"):
                    return md, "repo"
    legacy = LEGACY / "firmware/protocole-ble.md"
    if legacy.exists():
        return legacy, "legacy fallback"
    return None, "not found"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--firmware", help="path to firmware .ino")
    parser.add_argument("--protocol", help="path to protocol .md")
    args = parser.parse_args()

    firmware_path, fw_src = find_firmware(args.firmware)
    protocol_path, proto_src = find_protocol(args.protocol)
    print(f"firmware source: {firmware_path} ({fw_src})")
    print(f"protocol source: {protocol_path} ({proto_src})")
    if fw_src == "legacy fallback":
        warnings.append("firmware read from legacy panneau-audi tree; "
                        "re-run once nelo/firmware lands")
    if proto_src == "legacy fallback":
        warnings.append("protocol doc read from legacy panneau-audi tree")

    # 1. Catalog: firmware vs Swift, 44/44
    swift_catalog = (IOS / "NELO/Catalog/Catalog.swift").read_text()
    swift_rows = re.findall(
        r'PanelMessage\(index: (\d+), phrase: "((?:[^"\\]|\\.)*)", '
        r'lines: \[([^\]]*)\], tier: (\d+), condensed: (true|false), '
        r'block: \.(\w+), level: (\d+), smiley: (-?\d+), '
        r'smiley3D: (true|false)\)', swift_catalog)
    check("Swift catalog: 44 messages", len(swift_rows) == 44,
          f"{len(swift_rows)} found")

    if firmware_path and firmware_path.exists():
        src = firmware_path.read_text()
        fw_rows = re.findall(
            r'\{"([^"]*)", "([^"]*)", "([^"]*)", "([^"]*)", (\d+), '
            r'(true|false), (?:Bloc|Block)::(\w+), (\d+), (-?\d+), '
            r'(true|false)\}', src)
        check("firmware catalog: 44 messages", len(fw_rows) == 44,
              f"{len(fw_rows)} found")
        block_map = {  # firmware (French legacy or English) -> Swift case
            "Politesse": "politeness", "politeness": "politeness",
            "Politeness": "politeness",
            "Excuses": "excuses", "excuses": "excuses", "Apologies": "excuses",
            "Humour": "humor", "humor": "humor", "Humor": "humor",
            "Patience": "patience", "patience": "patience",
            "Hiver": "winter", "winter": "winter", "Winter": "winter",
            "Urgent": "urgent", "urgent": "urgent",
        }
        identical = len(fw_rows) == len(swift_rows) == 44
        for i, (f, s) in enumerate(zip(fw_rows, swift_rows)):
            fw_lines = [x for x in f[1:4] if x]
            sw_lines = re.findall(r'"((?:[^"\\]|\\.)*)"', s[2])
            ok = (int(s[0]) == i
                  and s[1].replace('\\"', '"') == f[0]
                  and sw_lines == fw_lines
                  and int(s[3]) == int(f[4]) and s[4] == f[5]
                  and s[5] == block_map.get(f[6], "?")
                  and int(s[6]) == int(f[7]) and int(s[7]) == int(f[8])
                  and s[8] == f[9])
            if not ok:
                identical = False
                print(f"  divergence at index {i}: firmware={f} swift={s}")
        check("catalog identical firmware vs iOS (44/44)", identical)

        ranges = [(0, 6), (7, 10), (11, 18), (19, 27), (28, 30), (31, 43)]
        swift_blocks = ["politeness", "excuses", "humor",
                        "patience", "winter", "urgent"]
        blocks_ok = all(
            block_map.get(fw_rows[i][6]) == swift_blocks[b]
            for b, (a, z) in enumerate(ranges) for i in range(a, z + 1)
        ) if len(fw_rows) == 44 else False
        check("block ranges B0-B5 match protocol", blocks_ok)
    else:
        check("firmware catalog found", False, str(firmware_path))

    # 2. UUIDs and device name
    swift_all = "\n".join(p.read_text()
                          for p in (IOS / "NELO").rglob("*.swift"))
    swift_uuids = set(re.findall(
        r"50414E4E-000[1-4]-4000-8000-00805F9B34FB", swift_all))
    check("Swift: 4 BLE UUIDs present", len(swift_uuids) == 4,
          str(sorted(swift_uuids)))
    if protocol_path and protocol_path.exists():
        doc_uuids = set(re.findall(
            r"50414E4E-000[1-4]-4000-8000-00805F9B34FB",
            protocol_path.read_text()))
        check("UUIDs match protocol document", swift_uuids == doc_uuids,
              f"swift={sorted(swift_uuids)} doc={sorted(doc_uuids)}")
    else:
        check("protocol document found", False, str(protocol_path))
    check('device name is "NELO"', 'deviceName = "NELO"' in swift_all)
    check("legacy PANNEAU-AUDI absent from iOS sources",
          "PANNEAU-AUDI" not in swift_all
          and "PANNEAU-AUDI" not in (IOS / "NELO/Info.plist").read_text())

    # 3. Protocol v1 command templates
    proto_swift = (IOS / "NELO/BLE/BLEProtocol.swift").read_text()
    templates = ['"M\\(i)"', '"S\\(i)"', '"T:\\(t)"', '"TS\\(s):\\(t)"',
                 '"TU:\\(t)"', '"TUS\\(s):\\(t)"', '"L\\(n)"', '"X"',
                 '"A"', '"R"', '"N"', '"P"', '"B\\(n)"', '"?"']
    missing = [t for t in templates if t not in proto_swift]
    check("protocol v1 commands M/S/T/TS/TU/TUS/L/X/A/R/N/P/B/? present",
          not missing, f"missing {missing}")

    # 4. Info.plist
    plist_path = IOS / "NELO/Info.plist"
    plist = plistlib.loads(plist_path.read_bytes())
    for key in ("NSBluetoothAlwaysUsageDescription",
                "NSMicrophoneUsageDescription",
                "NSSpeechRecognitionUsageDescription",
                "UIBackgroundModes"):
        check(f"Info.plist has {key}", key in plist)
    check("Info.plist bluetooth-central background mode",
          "bluetooth-central" in plist.get("UIBackgroundModes", []))
    check("Info.plist display name NELO",
          plist.get("CFBundleDisplayName") == "NELO")

    # 5. Xcode project references
    pbx_path = IOS / "NELO.xcodeproj/project.pbxproj"
    pbx = pbx_path.read_text()
    refs = set(re.findall(r"path = ([A-Za-z0-9_./-]+\.swift);", pbx))
    missing_refs = [r for r in sorted(refs)
                    if not (IOS / "NELO" / r).exists()
                    and not (IOS / "NELOTests" / r).exists()
                    and not (IOS / r).exists()]
    check("pbxproj: every referenced Swift file exists on disk",
          not missing_refs, str(missing_refs))
    on_disk = {str(p.relative_to(IOS / "NELO"))
               for p in (IOS / "NELO").rglob("*.swift")}
    on_disk |= {str(p.relative_to(IOS / "NELOTests"))
                for p in (IOS / "NELOTests").rglob("*.swift")}
    orphans = sorted(f for f in on_disk
                     if f not in refs and Path(f).name not in pbx)
    check("pbxproj: no orphan Swift file", not orphans, str(orphans))
    check("pbxproj: bundle id com.gpanu.nelo",
          "PRODUCT_BUNDLE_IDENTIFIER = com.gpanu.nelo;" in pbx)
    check("pbxproj: test bundle id com.gpanu.nelo.tests",
          "PRODUCT_BUNDLE_IDENTIFIER = com.gpanu.nelo.tests;" in pbx)
    check("pbxproj: Info.plist path exists",
          (IOS / "NELO/Info.plist").exists()
          and "INFOPLIST_FILE = NELO/Info.plist;" in pbx)
    check("pbxproj: entitlements path exists",
          (IOS / "NELO/NELO.entitlements").exists()
          and "CODE_SIGN_ENTITLEMENTS = NELO/NELO.entitlements;" in pbx)
    check("pbxproj: iOS 16 deployment target",
          "IPHONEOS_DEPLOYMENT_TARGET = 16.0;" in pbx)

    scheme_path = IOS / "NELO.xcodeproj/xcshareddata/xcschemes/NELO.xcscheme"
    check("scheme NELO.xcscheme exists", scheme_path.exists())
    if scheme_path.exists():
        scheme = scheme_path.read_text()
        blueprint_ids = set(re.findall(r'BlueprintIdentifier = "([0-9A-F]+)"',
                                       scheme))
        check("scheme blueprint ids resolve in pbxproj",
              bool(blueprint_ids) and blueprint_ids <= set(
                  re.findall(r"\b([0-9A-F]{24})\b", pbx)),
              str(blueprint_ids))
        check("scheme references NELO + NELOTests",
              "NELO.app" in scheme and "NELOTests.xctest" in scheme)

    # 6. Invariants: STOP dock, no external dependencies
    app_swift = (IOS / "NELO/App/NELOApp.swift").read_text()
    check("permanent STOP dock in root view (all tabs)",
          "StopButton" in app_swift and "TabView" in app_swift)
    check("no external dependencies (no Package.swift)",
          not (IOS / "Package.swift").exists()
          and not (REPO / "Package.swift").exists())

    print()
    for w in warnings:
        print(f"WARNING: {w}")
    if failures:
        print(f"{len(failures)} FAILURE(S): {failures}")
        return 1
    print("ALL COHERENT")
    return 0


if __name__ == "__main__":
    sys.exit(main())
