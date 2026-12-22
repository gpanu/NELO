# NELO — iOS app

SwiftUI companion app for the NELO rear-window message panel
(ESP32-S3 + TFT). iOS 16+, SwiftUI, no external dependencies.
Georges develops from Windows + iPhone, no Mac: the app is built
in GitHub Actions and sideloaded with AltStore.

> **Open question for Georges — UI language.** All code identifiers
> and comments are English. The 44 catalog phrases are product
> content and are never translated. User-facing UI text (tabs,
> buttons, settings, permission prompts, diagnostic log) is still
> French, exactly as in the wave-2 app, pending his decision:
> keep French UI, or translate the UI chrome to English too.
> Nothing was silently translated.

## Architecture

```
ios/
  NELO.xcodeproj/          project + shared scheme NELO
  NELO/
    App/NELOApp.swift      entry point, tab bar, permanent STOP dock
    BLE/
      BLEProtocol.swift    protocol v1 commands/responses/state parsing
      PanelBLE.swift       CoreBluetooth manager, paced send queue
    Catalog/Catalog.swift  44 messages M0-M43 + 20 smileys (stable forever)
    Design/                design system, TFT preview, smiley drawings
    Logic/
      Store.swift          learning base: favorites, counts, most
                           popular, custom texts (local JSON)
      Normalization.swift  panel text normalization, mirror of firmware
      Similarity.swift     voice matching, auto-send gate, content guardrail
    Voice/Transcription.swift  on-device fr-CA speech recognition
    Views/                 Home, Messages, Voice/Text, Smileys, Settings
    Info.plist             display name NELO, BLE/mic/speech usage strings
    NELO.entitlements      empty (free-account sideloading)
  NELOTests/LogicTests.swift   pure-logic unit tests
  tools/
    verify-coherence.py    firmware <-> app coherence (see below)
    check-english.py       English-only check on identifiers/comments
```

Invariants:

- **Catalog indexes M0-M43 are stable forever.** New messages are
  appended, never reordered, or favorites would point at the wrong
  message after an update.
- **BLE protocol v1** text commands: `M0-M43`, `S0-S19`,
  `T:` / `TS<n>:` / `TU:` / `TUS<n>:`, `L0-L2`, `X` (STOP), `A`,
  `R`, `N`/`P`, `B0-B5`, `?`. UUIDs and the advertised device name
  `NELO` match `docs/ble-protocol.md`. (Phase 1 renamed the device
  from `PANNEAU-AUDI` to `NELO`; UUIDs unchanged. The app scans by
  service UUID, so the name is only a label — but it must match
  what the panel advertises and what nRF Connect shows.)
- **STOP dock is permanent** below the tab bar on every tab, never
  behind a scroll view.
- **Voice**: fr-CA on-device transcription only (nothing leaves
  the phone; if on-device recognition is unavailable the feature
  disables itself rather than using the cloud). Dictation is
  matched against the catalog by similarity. Auto-send happens
  only at very high score with margin over the runner-up, only
  for catalog messages, and only if Georges enabled the opt-in
  (off by default; urgent messages have a higher bar). Free
  dictated text is always tap-validated, never auto-sent, and a
  content guardrail refuses insulting summaries. Messages stay
  light and respectful.
- **Learning base**: favorites + send counts + most-popular +
  custom texts persist in `nelo-store.json` in the app sandbox.
  No account, no network.
- Bundle id `com.gpanu.nelo` (tests `com.gpanu.nelo.tests`).
  The wave-2 app was never installed, so there is no installed
  data to preserve; AltStore re-signs with the free Apple ID
  anyway. If the old app had been installed, favorites would not
  carry over to the new bundle id.

## Coherence checks (no Mac needed)

```
python3 ios/tools/verify-coherence.py
python3 ios/tools/check-english.py
```

`verify-coherence.py` parses the firmware `MESSAGES` table and the
Swift catalog and requires them identical 44/44 (phrase, TFT lines,
tier, condensed, block, level, smiley, 3D), checks block ranges
B0-B5, BLE UUIDs against the protocol document, device name NELO,
command templates, Info.plist keys, and that every Swift file
referenced by the Xcode project exists on disk with no orphans.
`check-english.py` fails on French words/accents in identifiers
and comments; string literals (catalog, UI, voice data, wire
strings) are excluded and counted.

## How CI builds

`.github/workflows/ios.yml` (repo root) runs on a macOS runner on
push/PR touching `ios/**` or `firmware/**`, and manually via
workflow_dispatch:

1. Coherence + English checks (Python).
2. Unit tests on an available iPhone simulator
   (`xcodebuild test`, signing disabled).
3. Release build for real iPhone, **unsigned**
   (`CODE_SIGNING_ALLOWED=NO`), build number = run number.
4. Packages `Payload/NELO.app` into `NELO.ipa` and uploads it as
   the `NELO-ipa` artifact (14-day retention).

No Apple credentials exist in CI. Signing happens on Georges'
Windows PC at install time.

## Installation from Windows (AltStore)

1. Download the `NELO-ipa` artifact from the GitHub Actions run
   and unzip it to get `NELO.ipa`.
2. One-time setup: install iTunes + iCloud for Windows (versions
   from the official AltStore guide), then AltServer from
   altstore.io; run AltServer as administrator, plug the iPhone
   in by USB, trust the computer, enable Wi-Fi sync in iTunes,
   enable Developer Mode on the iPhone (Settings, Privacy &
   Security; iOS 17.4+ for current AltStore Classic), then
   AltServer tray icon > Install AltStore. Sign in with the free
   Apple ID when AltServer asks; trust the developer profile on
   the iPhone (Settings, General, VPN & Device Management).
3. Send `NELO.ipa` to the iPhone (Files app or a download link),
   open AltStore > My Apps > **+**, pick `NELO.ipa`.
4. Open NELO and accept Bluetooth, microphone and speech
   recognition permissions.

Free-account limits, assumed and documented in-app:

- **7-day renewal**: refresh in AltStore (My Apps > Refresh All)
  before day 7, ideally with Remote AltServer enabled and a
  weekly reminder. After expiry the app will not open until
  refreshed, but its data stays.
- **Never delete the expired app** before refreshing: deleting
  wipes favorites, counts and custom texts.
- **3 sideloaded apps max**, and AltStore itself counts as one,
  leaving 2 slots including NELO.

Paid alternatives (TestFlight / Apple Developer, 99 USD/year,
90-day builds) are a later decision for Georges only; nothing is
purchased or enrolled by the agent.

## Pairing with the panel

1. Power the panel; check BONJOUR on the TFT (press K4 once if
   the screen is black).
2. First pairing only: hold **K1 + K4 together for 2 seconds**
   on the panel, then release. The TFT shows the pairing window.
   (On the very first boot with no bond, the window opens by
   itself for 60 seconds.)
3. In NELO, tap the search button if it is not already scanning.
   The panel advertises as **NELO**.
4. Enter the 6-digit code shown on the panel's TFT when iOS asks.
5. Afterwards the phone reconnects automatically, no code.
   One phone at a time; pairing only while parked, code facing
   the rear window.

To forget: Settings tab > forget the panel, plus K1+K4 held
5 seconds on the panel to erase bonds, plus "Forget This Device"
in iPhone Bluetooth settings if re-pairing loops.

## Known limits (frank)

- **Swift has never been compiled in the development VM** (no
  Xcode there). The first GitHub Actions run is the first real
  compile; expect possible small fixups from its log.
- **Voice is untested on a real device**: on-device fr-CA
  availability, partial/final transcription timing and the
  similarity thresholds are reasoned, not measured.
- **BLE pairing with iOS is unproven on Georges' hardware**:
  bonding/MITM flow, negotiated MTU, range through the rear
  window. nRF Connect remains the reference tool to isolate
  panel vs app problems.
- UI text is French pending Georges' decision (see top).
- The diagnostic log in Settings is the reporting channel from
  Windows: share it after any BLE problem.
