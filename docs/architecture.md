# NELO — architecture

System architecture as built through 2026-12-22 and carried into Phase 1.
Dates are given so claims can be checked against sources. Catalog message
strings are Georges' product content, quoted exactly where they appear;
everything else is English.

## Product in one view

```text
  Georges / passenger
        |
        +-- physical buttons K1-K4 (always master)
        |
        +-- iPhone app (SwiftUI) --BLE protocol v1--> ESP32-S3 firmware
        |        favorites, catalog, voice, text          |
        |                                          TFT 160x128 landscape
        +-- nRF Connect (reference / fallback)      facing rearward
```

The panel is a proximity instrument: readable by the driver behind at
urban following distance, not a highway sign. Expected readability
(physics, wave-3 study 2026-12-22): comfortable at 5 m for large-tier
messages, real effort at 10 m, text out of reach at 20 m (the smiley shape
stays recognizable farther). If 20 m is ever wanted, the answer is a bigger
screen, not a setting — the smiley coordinates are parametric relative to
the viewport precisely so they can scale to a much larger screen later.

## Repository layout (Phase 1 target)

```text
firmware/nelo/nelo.ino + headers   ESP32-S3 sketch (Arduino)
ios/                               NELO SwiftUI app, iOS 16+
.github/workflows/firmware.yml     firmware CI compile
.github/workflows/ios.yml          iOS CI compile, unsigned .ipa artifact
docs/                              this documentation set
ANTIGRAVITY_HANDOFF.md             exhaustive final-phase handoff
```

## Firmware architecture

Single Arduino sketch plus headers, ESP32-S3-DevKitC-1 N16R8, Adafruit
GFX + Adafruit ST7735, NimBLE-Arduino **2.6.1 pinned** for BLE.

### Display and rendering

- Landscape 160x128. Continuous animation at about 50 fps with **double
  buffering** (animations v2, validated by Georges on the real TFT
  2026-12-21 23:22). Never degrade smoothness or introduce flicker.
- Design system v4 (2026-12-22, after v3 was judged non-uniform and
  non-ergonomic by Georges): strict grid, **4-color palette** (black,
  white, yellow, amber), type scale **22 / 18 / 15 / 12 pt**, minimum
  capital height 17 px on the 128 px height, 6-block ring indicator.
  Palette note: Georges allows a red/blue **fixed** accent (2026-12-21),
  but the shipped v4 palette contains no red/blue at all, and the wave-3
  legality study recommends keeping it that way. **No strobe, ever** —
  "on est pas la police" (Georges, 2026-12-21). State durations stay
  around 1 s or more with soft fades so cycles never read as flashing.
- Brightness levels DAY / DUSK / NIGHT = PWM 255 / 140 / 64 (real values
  in code; a "255/110 class" figure in one wave-3 brief was not the code
  value). K4 long-press cycles; BLE `L0`-`L2` sets absolutely; choice
  persisted in NVS across reboot.

### States and broadcast sequences

Core states: home (full / dimmed), preview (button browsing), broadcast,
rest (black screen, BLE alive), pairing window. Buttons browse with
preview, then broadcast; the phone broadcasts immediately without preview.
Last explicit intent wins; no queue; a rejected command changes nothing;
buttons are always master.

Broadcast timing (real firmware values, wave-3 readout 2026-12-22):

- Urgent block: text 3.0 s -> smiley 0.9 s -> text 3.0 s (text first —
  the warning must read before the smiley).
- Other blocks: smiley 1.1 s -> text 2.4 s -> smiley 0.9 s -> text 2.4 s.
- Night mode: a single social cycle; urgent keeps text -> smiley -> text.
- Smiley alone (`S0`-`S19`): 2.5 s, 1.8 s at night.
- Custom social text: 4.0 s, 3.0 s at night.

### Catalog and smileys

- **44 messages, M0-M43, indexes stable forever** (append only, never
  reorder). Six blocks: Politesse (M0-M6), Excuses (M7-M10), Humour
  (M11-M18), Patience (M19-M27), Hiver (M28-M30), Urgent (M31-M43).
  Final triage by Georges, 2026-12-21: natural Reddit/Québec tone, no
  formal French. Two display layers: natural phrase in the app, uppercase
  accent-free rendering on the TFT. Full table in
  `ANTIGRAVITY_HANDOFF.md`.
- **20 animated smileys**: 10 in 2D (S0-S9) + 10 in 3D (S10-S19), same
  order: WOW, CHOC, MDR, OUPS/CHILL, POKER/COEUR, BOSS, POUCE/ETOURDI,
  SALUT/GO, FRETTE/PARTY, ALERTE. Parametric vector drawing, coordinates
  relative to the viewport, reusable on a larger screen. Every catalog
  message has at least one associated smiley (association table finalized
  2026-12-21). Smiley v1 was validated on the TFT, then judged crude;
  animations v2 are the validated baseline.
- Message content red line (Petrică's limit, set 2026-11-27): light and
  respectful messages only. The one swear word in the catalog is a
  reaction ("oh shit"), never aimed at anyone, per Georges' triage.

### BLE

Protocol v1 text commands over one service, three characteristics
(CMD / STATE / INFO), secure pairing with TFT passkey, physical pairing
window K1+K4. Phase 1 renames the advertised device PANNEAU-AUDI -> NELO;
UUIDs unchanged. Full specification: [ble-protocol.md](ble-protocol.md).
Architecture constraint from QA: the BLE callback never touches the
screen, SPI, or the state machine; it copies into a fixed buffer and
`loop()` processes at most one command per iteration, which is what makes
the parser testable off-board. No `delay`, no Arduino `String` in the
sketch (fixed char buffers).

### Arduino IDE trap

The Arduino IDE auto-generates prototypes at the top of the `.ino`; a
custom type declared lower breaks compilation in the IDE while plain g++
passes (hit for real on 2026-12-21, `Etat was not declared`). Rule: declare
types before functions, and QA must simulate the IDE prototype insertion.

## iOS app architecture

SwiftUI, iOS 16+, no external dependencies, built in the cloud because
Georges is on Windows + iPhone with no Mac (corrected by him 2026-12-22;
an earlier plan wrongly assumed a Mac). Wave 2 delivered 2026-12-22
~01:11; installation deferred by Georges ("Je ferai ça après"). Never
compiled on a Mac, never installed, never paired — frank status.

- 5 tabs on one design system: Home, Messages, Voice, Smileys, Settings
  (original French UI labels: Accueil, Messages, Voix, Smileys, Réglages —
  UI string language FR vs EN is an open question for Georges; code and
  docs are English, catalog strings stay exact).
- Guided BLE connection with TFT code; catalog 44 in 6 blocks, generated
  from the firmware and verified identical by script; search; big animated
  smiley buttons with the message phrase in small type underneath,
  recognizable at a glance.
- **Learning base**: usage counters, "Plus populaires" (most popular) on
  top, "Favoris" (favorites) pinned by Georges, rest by category.
  Favorites and counters persisted. Frequent free-text summaries are
  proposed for addition to the base.
- **STOP dock**: huge STOP always visible on every screen.
- Custom text with TFT preview before sending; normalized echo shown.
- Brightness DAY/DUSK/NIGHT control.
- Exportable diagnostic journal (Settings -> diagnostic journal -> Share).
- Protocol compliance to the letter: stable M0-M43, rate limits, duplicate
  handling on broadcasts only, OK/ERR/EVT responses, state re-read.

### Voice logic

Georges' confirmed principle (2026-12-21): he speaks, the message/emotion
shows in near real time; voice is a **filter by word** over the preset
buttons, not free transcription. Implemented approach (hybrid, the option
Petrică recommended; Georges' explicit mode choice was still pending when
the app was built — do not presume it):

1. On-device speech recognition, fr-CA.
2. Normalization, then similarity/intent search in the preset catalog
   with a confidence score; the grid filters/reorders so matching messages
   come first.
3. Auto-send only if the score is very high **and** the option is enabled;
   otherwise tap to validate. Short summary as fallback, shown in the app
   before sending when possible; word-for-word only as a special
   parked/passenger mode.
4. App-side queue respecting end of broadcast — never two messages
   overwriting each other.
5. Safety: passenger operates, or dictation while parked. The driver does
   not manipulate the phone while driving (also the Québec legal position,
   see [hardware-installation.md](hardware-installation.md)).

## Build / deployment architecture

- **Firmware**: Arduino IDE on Windows for Georges; `firmware.yml` CI
  compile as the regression gate. NimBLE-Arduino 2.6.1 pinned everywhere.
- **iOS**: GitHub Actions macOS runner compiles, runs simulator tests,
  produces unsigned `.ipa` artifact; no Apple ID in CI. AltStore +
  AltServer on Windows sign and install with a free Apple account:
  **7-day renewal**, max 3 sideloaded apps (AltStore counts as one),
  iOS 17.4 minimum for recent AltStore Classic, Developer Mode on.
  SideStore is plan B (same limits, more fragile in 2026). TestFlight
  needs the 99 USD/year Apple Developer account (90-day builds) — Georges'
  decision only, nothing purchased. Safari has no Web Bluetooth on iPhone;
  the Web Bluetooth test page is Chrome Android/desktop only. nRF Connect
  on iPhone is the immediate fallback controller.
- **Repository**: https://github.com/gpanu/NELO, created by Georges. At
  Phase 1 delivery: built locally, ready to push, **no push yet**, and the
  repo returns 404 to the Muse connector (not yet selected for the Muse
  app). Petrică does install/push/GitHub herself; Georges is involved only
  where absolutely impossible otherwise (e.g. selecting the repo, entering
  his Apple credentials in AltServer, physical tests).

## Car installation architecture (summary)

Reversible **level 1 first** (quality USB car charger on a switched 12 V
socket, reversible mount, mandatory anti-projectile tether, no drilling);
permanent wired level 2 only after a successful road test. ACC-switched
power, not permanent. Low cable routing along the door sill, never roof /
C-pillar (curtain airbag). Enclosure nominal 76.2 x 42.2 x 32 mm, **no
measured dimensions**, PETG default / ASA superior, PLA disqualified.
Detail: [hardware-installation.md](hardware-installation.md).
