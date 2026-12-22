# NELO — known unknowns

Frank list of what is not known, not measured, or not decided as of
Phase 1 delivery (sources through 2026-12-22). Rule: never suppose —
verify in memory/sources, measure, or ask Georges. His latest word
outranks this file.

## Hardware unknowns

- **No measured dimensions.** ESP32 (about 69x28 mm), TFT module (about
  55x35 mm), active area (about 35x28 mm, also written about 36x29 mm in
  the readability study) are class values. Enclosure 76.2 x 42.2 x 32 mm
  is nominal. Caliper list exists in the wave-3 enclosure study; it has
  not been filled in. Do not print the final enclosure before measuring.
- Which side the K1-K4 column falls on in landscape (depends on the
  module's real rotation direction) — confirm at measurement time.
- Button electrical behavior was assumed `INPUT_PULLUP`, pressed = LOW,
  at first wiring; the 4-button code note still says "INPUT_PULLUP not
  confirmed" in one record, while the wave-3 wiring study states it as
  firmware fact. Confirm on hardware at next upload and close this.
- Tools owned outside the inventoried kit: soldering iron, multimeter,
  crimp tool, caliper — unknown. The inventory (closed 2026-12-20) has
  none of them. Ask Georges before any purchase list is acted on.
- Printer access (enclosed or not) decides PETG vs ASA — unknown.

## Electrical unknowns

- Real current draw in all states (rest / DAY broadcast / NIGHT) —
  calculated only. Measure before permanent install; re-verify margins if
  peak exceeds 0.6 A at 5 V.
- Whether Georges' 12 V socket(s) are ACC-switched or permanent, and which
  circuit a fuse tap would use — no fuse number is asserted; manual +
  multimeter decide.
- Crank-dip behavior (reboot or ride-through) — unobserved.
- Buck module choice: specification exists, no part selected or bought.
- Cable length by string measurement in the actual car — not done.

## Firmware / BLE unknowns

- Everything radio: real pairing, MTU, long writes, heap after connect,
  range behind glass. NimBLE-Arduino 2.6.1 + core 3.3.x combination
  unproven on Georges' board.
- Design v4 verdict from Georges on the real TFT — pending.
- BLE QA count: 372/372 vs 381/381 in same-night sources (see
  [validation.md](validation.md)). Re-run and record.
- Brightness 255/140/64 in real sun / real night behind tinted glass —
  untested; adjust one variable at a time after the readability protocol.

## iOS unknowns

- First GitHub Actions compile: unproven. First AltStore install:
  unproven. iOS version on Georges' iPhone vs AltStore Classic minimum
  (17.4): not recorded here — check, do not assume.
- Voice: fr-CA recognition quality in a moving car, similarity thresholds,
  auto-send confidence bar — untuned on real speech. Georges' explicit
  choice among transcription modes (free brief / similarity / hybrid) was
  still pending when the hybrid was built.
- UI string language: app UI was built in French (Accueil, Messages,
  Voix, Smileys, Réglages) while Phase 1 code/docs are English. FR vs EN
  for UI strings is Georges' decision. Catalog strings are not UI strings;
  they stay exact either way.
- AltStore 7-day renewal vs TestFlight 99 USD/year: Georges' decision,
  nothing purchased, no account enrolled.

## Product / legal unknowns

- POLICE DEVANT (M33) / RADAR DEVANT (M41): keep or remove — decision
  pending Georges, with the legality notes in front of him.
- Rearward message screen legality in Québec: grey zone, no specific text
  found; municipal rules unverified. Not legal advice anywhere in this
  repo.
- Readability behind his tinted rear glass, day/night/fog/frost — protocol
  written, zero runs.
- Bigger screen later (the original step-4 question): undecided; smiley
  coordinates are parametric so the option stays open. LED strip
  complement also mentioned in the original plan, unexplored.
- License: not chosen; Georges' decision (see `LICENSE.md`).
- Repository https://github.com/gpanu/NELO is not yet selected for the
  Muse app (404 to the Muse connector); selection is Georges' step, and
  no push has happened yet at Phase 1 delivery.

## Process unknowns / contradictions found in sources

- QA BLE count 372 vs 381 (above).
- Active area about 35x28 mm (enclosure study) vs about 36x29 mm
  (readability study) — both nominal, measurement closes it.
- One wave-3 brief said brightness "255/110 class"; code value is
  255/140/64. Code wins.
- Georges allowed red/blue fixed accent; shipped v4 palette has no
  red/blue. Both facts stand; legality study recommends keeping it so.
- Early plan assumed a Mac for the iOS app; Georges corrected: Windows +
  iPhone, no Mac (2026-12-22). Cloud compile + AltStore is the path.
- Catalog size: 43 messages in the triage/simulation records, 44 in the
  shipped firmware/app (M0-M43). Shipped count wins; indexes are what
  matter and they are stable.
