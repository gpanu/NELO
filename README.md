# NELO

NELO is a small rear-window message panel for a car: an ESP32-S3 drives a
1.8-inch TFT display facing the driver behind, showing short, light,
respectful messages and animated smileys. It is controlled by four physical
buttons on the display module (K1-K4) and, over Bluetooth Low Energy, by an
iPhone app with favorites, a full catalog, custom text, and voice filtering.

The product idea, the message catalog, and every product decision are
Georges'. Phase 1 is a finished, buildable project handed over by Petrică;
Antigravity then takes over the final phase and deployment. The exhaustive
handoff document is [ANTIGRAVITY_HANDOFF.md](ANTIGRAVITY_HANDOFF.md) —
Antigravity should need nothing else.

> Language note: all code and documentation are in English. The catalog
> message strings are Georges' product content (natural Québec French and
> slang, triaged by him on 2026-12-21) and are quoted exactly, never
> translated or "corrected".

## Status — frank, Phase 1

Validated on Georges' real hardware:

- Step 1 screen test succeeded on 2026-12-20 (photo-validated).
- 4-button wiring validated by photo on 2026-12-21.
- Smiley animations v2 validated by Georges on the real TFT on
  2026-12-21 at 23:22 ("annimations beaucoup mieux"). Never degrade them.
- 44-message catalog (M0-M43), final triage by Georges on 2026-12-21.

Built and tested off-board, **never yet run on the real hardware / phone**:

- BLE firmware v5 (NimBLE-Arduino 2.6.1 pinned, secure pairing with a code
  shown on the TFT). No radio test on Georges' board yet.
- iOS app (SwiftUI, iOS 16+). Never compiled on a Mac, never installed,
  never paired. Georges deferred installation ("Je ferai ça après",
  2026-12-22).
- Car installation (power, enclosure, mounting, road test). Nothing
  purchased, no dimensions measured, nothing installed in the car.

See [docs/validation.md](docs/validation.md) for the evidence summary and
[docs/known-unknowns.md](docs/known-unknowns.md) for what is not known.

## Repository layout

```text
NELO/
  README.md                  this file
  ANTIGRAVITY_HANDOFF.md     exhaustive handoff for the final phase
  LICENSE.md                 placeholder — license is Georges' decision
  docs/
    architecture.md          system architecture
    ble-protocol.md          BLE protocol v1, full specification
    wiring.md                exact wiring, breadboard map, 12-color code
    hardware-installation.md car installation summary (power, enclosure)
    validation.md            evidence: simulated vs real
    known-unknowns.md        open unknowns, frank list
    flashing.md              web flasher (primary) + IDE fallback
  firmware/
    nelo/
      nelo.ino               ESP32-S3 firmware sketch
      *.h                    headers (smileys, fonts, catalog, BLE)
  web-flasher/               ESP Web Tools page + manifest (Pages)
  ios/                       NELO SwiftUI app (iOS 16+)
  .github/workflows/
    firmware.yml             firmware CI compile
    ios.yml                  iOS CI compile (macOS runner, unsigned .ipa)
    pages.yml                build + merge firmware, deploy web flasher
```

Repository: https://github.com/gpanu/NELO (created by Georges). At Phase 1
delivery the code is built locally, ready to push; no push has happened yet
and the repository is not yet selected for the Muse app (it returns 404 to
the Muse connector). Selecting it is Georges' step — see the handoff.

## Hardware in one paragraph

ESP32-S3-DevKitC-1 **N16R8**, two USB-C ports — **not** a SuperMini (that
misidentification happened once, on 2026-12-20; do not repeat it). Display:
1.8-inch TFT, ST7735S controller, 128x160 native, used in landscape
160x128, with buttons K1-K4 on the module. Wiring: VCC = 3V3 (**never
5V**), GND, SCL = GPIO12, SDA = GPIO11, CS = GPIO10, DC = GPIO9,
RST = GPIO8, BLK = GPIO7, K1 = GPIO4, K2 = GPIO5, K3 = GPIO6, K4 = GPIO14.
Full table and breadboard map: [docs/wiring.md](docs/wiring.md).

## Quickstart

Georges is on Windows + iPhone, no Mac. Petrică's mandate is to do
everything herself (install, push, GitHub) and involve Georges only when
absolutely impossible otherwise. Commands given to Georges go alone in code
blocks, one gesture per numbered line — he pastes literally.

### Firmware: flash from the browser (primary path)

Minimal-involvement path, added because Georges' Windows laptop is
paired with the assistant but offers no computer control and no file
access — nobody can drive his Arduino IDE for him. GitHub Actions
compiles the pinned firmware and publishes an ESP Web Tools page;
Georges only plugs in, clicks, and picks the port. Full procedure,
Pages enablement, and troubleshooting: [docs/flashing.md](docs/flashing.md).

1. Plug the ESP32 into the Windows computer with a USB-C cable (either
   USB-C port; use whichever appears). Safety first: TFT VCC = 3V3,
   never 5V.
2. Open https://gpanu.github.io/NELO/web-flasher/ in Chrome (Edge also
   works; Safari/iPhone cannot — no Web Serial there).
3. Click Connect, pick the ESP32 port, click Connect in Chrome's list.
4. Click Install NELO, confirm, choose erase if asked, wait for
   completion. White-blue screen afterwards: press RST once.

Frank: the page cannot be live-tested until the repo is pushed and
GitHub Pages is enabled (Settings → Pages → Source: GitHub Actions;
free Pages needs a public repo — check plan/visibility). Until then,
and as permanent fallback, use the Arduino IDE path below.

### Firmware fallback: build and flash with the Arduino IDE

1. Install the Arduino IDE on Windows.
2. In the IDE, open Sketch, then Include Library, then Manage Libraries.
3. Install NimBLE-Arduino version **2.6.1 exactly** (pinned; other versions
   are untested).
4. Verify Adafruit GFX and Adafruit ST7735 libraries are installed.
5. ESP32 Arduino core: 3.3.x series recommended with NimBLE 2.6.1.
6. Board: ESP32S3 Dev Module. Flash 16 MB. PSRAM: OPI. USB CDC Enabled.
7. Partition Scheme: Huge APP or a 16 MB scheme.
8. Open `firmware/nelo/nelo.ino` (keep its headers in the same folder).
9. Connect the board by USB-C, select its COM port, Upload.
10. If the screen stays white-blue after upload, press RST once: the board
    can stay in download mode (observed 2026-12-20).

Arduino IDE trap, learned the hard way on 2026-12-21: the IDE auto-generates
function prototypes at the top of the `.ino`. Any custom type used in a
function signature must be declared **before** the functions, or compilation
fails in the IDE even though plain g++ passes.

### First pairing (iPhone, nRF Connect as the reference tool)

1. Power the panel; check the home screen. If black, press K4 once.
2. Hold K1 and K4 together for 2 seconds, then release. The screen shows
   the pairing window. (Hold 5 seconds instead to erase all bonds.)
3. In nRF Connect, connect to the device named **NELO** (renamed from
   PANNEAU-AUDI in Phase 1; UUIDs unchanged).
4. Enable notifications on the state characteristic (`...0003`).
5. Write `?` to the command characteristic (`...0002`); the TFT shows a
   6-digit code; type it on the iPhone when asked.
6. Write `M0` to broadcast the first catalog message; write `X` to stop.

Full protocol and the complete 32-step nRF Connect test:
[docs/ble-protocol.md](docs/ble-protocol.md).

### iOS app: build in the cloud, install from Windows

1. Push to GitHub; the `ios.yml` workflow compiles on a macOS runner and
   produces an unsigned `.ipa` artifact. No Apple credentials in CI.
2. Download the `.ipa` artifact on Windows.
3. Install AltStore + AltServer on Windows (free Apple account).
4. Install the `.ipa` through AltStore on the iPhone.
5. Renew every **7 days** (free-account limit); never delete an expired app
   before refreshing it — favorites and counters are preserved by refresh.
6. Maximum 3 sideloaded apps; AltStore counts as one.

TestFlight is the alternative (Apple Developer account, 99 USD/year, builds
valid 90 days) — Georges' decision, nothing purchased. Step-by-step detail
is in [ANTIGRAVITY_HANDOFF.md](ANTIGRAVITY_HANDOFF.md).

## Red lines (summary)

- Messages are light and respectful only. Red/blue fixed accent is allowed;
  **no strobe, no imitation of emergency lights** ("on est pas la police",
  Georges, 2026-12-21).
- Catalog indexes M0-M43 are stable forever. Append only, never reorder.
- Buttons are always master, phone connected or not.
- VCC = 3V3, never 5V. The 5V pin stays empty.
- Car install: reversible level 1 first, anti-projectile tether mandatory,
  ACC-switched power (not permanent), passenger operates everything while
  driving.
- Never suppose: verify in memory/sources, or ask Georges. His latest word
  outranks stored notes.

## Documentation

- [ANTIGRAVITY_HANDOFF.md](ANTIGRAVITY_HANDOFF.md) — start here for the
  final phase.
- [docs/architecture.md](docs/architecture.md)
- [docs/ble-protocol.md](docs/ble-protocol.md)
- [docs/wiring.md](docs/wiring.md)
- [docs/hardware-installation.md](docs/hardware-installation.md)
- [docs/validation.md](docs/validation.md)
- [docs/known-unknowns.md](docs/known-unknowns.md)
- [docs/flashing.md](docs/flashing.md) — web flasher first, IDE fallback
