# NELO firmware - build evidence

Real compile performed 2026-12-22 in the project VM
(Linux x86_64). This is a compile proof only: nothing here
was flashed, and the BLE radio path has never run on real
hardware yet.

## Toolchain (exact versions)

| Component | Version |
|---|---|
| arduino-cli | 1.6.1 (commit 36efbd95c) |
| Arduino ESP32 core (`esp32:esp32`) | 3.3.13 |
| NimBLE-Arduino | 2.6.1 (pinned exactly) |
| Adafruit GFX Library | 1.13.0 |
| Adafruit ST7735 and ST7789 Library | 1.12.0 |
| Adafruit BusIO (dependency) | 1.17.4 |

arduino-cli lives outside the repo at
`~/workspace/tools/arduino-cli/` in the VM. Note: this VM's
egress proxy rejects the HEAD requests arduino-cli uses for
downloads, so the core/library archives were pre-downloaded
with curl into the arduino-cli staging cache and verified
against the SHA-256 checksums in the official package/library
indexes before installation. On a normal network (Georges'
PC, GitHub Actions) plain `core install` / `lib install`
works without that workaround.

## Compile command (green)

From the repository root:

```
arduino-cli compile \
  --fqbn "esp32:esp32:esp32s3:FlashSize=16M,PSRAM=opi,CDCOnBoot=cdc,PartitionScheme=huge_app" \
  --output-dir /tmp/nelo-build \
  firmware/nelo
```

Board: ESP32S3 Dev Module (ESP32-S3-DevKitC-1 N16R8),
Flash 16 MB, OPI PSRAM, USB CDC on boot, Huge APP partition.

Result: **success, zero warnings** (also re-run with
`--warnings all`), about 3 min 22 s cold on this VM.

```
Sketch uses 679306 bytes (21%) of program storage space. Maximum is 3145728 bytes.
Global variables use 35500 bytes (10%) of dynamic memory, leaving 292180 bytes for local variables. Maximum is 327680 bytes.
```

Artifacts produced:

| File | Size (bytes) |
|---|---|
| nelo.ino.bin | 679,456 |
| nelo.ino.bootloader.bin | 20,000 |
| nelo.ino.partitions.bin | 3,072 |
| nelo.ino.merged.bin | 16,777,216 |

`nelo.ino.bin` SHA-256:
`d23eb2f721a8a5c3bc9167369a1bdd02fa00c060dfc77bfa120d7cea98a3f281`

## Reproducible profile (`nelo/sketch.yaml`)

`arduino-cli compile --profile nelo firmware/nelo` pins the
same platform, board options and library versions. In this
VM the profile file is parsed and its four libraries resolve
and install from the verified cache, but the profile's
platform download is blocked by the proxy HEAD issue above,
so a full profile-mode compile is **not proven here**; the
equivalent explicit-FQBN compile above (same pinned versions)
is green. `default_profile` is intentionally not set: with
it, even an explicit-FQBN compile tries to load the profile
platform first. The GitHub Actions workflow
(`.github/workflows/firmware.yml`) uses the explicit-FQBN
form with the same pins and uploads the `.bin` as an artifact;
its first real run is still unproven.

## Behavior-preservation checks

The English rewrite is a mechanical rename + comment
translation of the v5 sources
(`etape3-messages-smileys.ino`, `smileys.h`,
`panneau-fonts.h`):

- Token-stream comparison (code tokens, comments and string
  contents excluded, rename map applied to the original):
  **identical** for all three files
  (14,704 / 21,636 / 33,346 tokens). No logic change.
- String comparison: every catalog phrase, TFT line,
  on-screen label, BLE wire token and NVS key is byte-identical
  to v5. The only changed strings are Serial debug messages
  (translated to English), the include name
  (`panneau-fonts.h` -> `nelo-fonts.h`), and the advertised
  device name `PANNEAU-AUDI` -> `NELO` (including the INFO
  characteristic value; UUIDs unchanged).
- English check: identifiers and comments scanned for French
  vocabulary and non-ASCII characters - clean, except the
  product-content strings listed in `README.md` (catalog,
  on-screen labels, wire protocol, NVS keys, smiley name
  labels), which are kept exactly by design.

## Unproven

- Flashing and running on Georges' ESP32-S3 (next step).
- BLE pairing with a real iPhone, negotiated MTU, long reads
  at MTU 23, free heap after connection, range behind the
  rear window.
- Full profile-mode compile and first GitHub Actions run.
- Arduino IDE build on Windows (same core/libraries/settings
  documented in `README.md`).
