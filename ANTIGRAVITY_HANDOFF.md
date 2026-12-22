# NELO — Antigravity handoff (Phase 1 -> final phase)

This document is exhaustive by design: Antigravity takes over the final
phase and deployment of NELO and should need nothing else. It states what
the product is, what Georges decided, what is proven, what has **never**
been tested, and the exact ordered next steps.

Language: all code and documentation are in English, no franglais. The
catalog message strings are Georges' product content and are quoted
exactly (natural Québec French / slang). BLE wire tokens and state field
names are protocol and stay as-is.

Dates are cited for every load-bearing fact so claims can be checked.
Sources synthesized here: match plan (2026-12-20, updated 2026-12-22),
field final-step plan (2026-12-22), BLE protocol (firmware v5,
2026-12-22), smiley/message association (2026-12-21), Windows install
guide and wave-2 app readme (2026-12-22), wave-3 studies 01-06 plus parts
list (2026-12-22), project journal (2026-12-20/21), voice-mode choice
note (2026-12-21), maker-projects memory record (through 2026-12-22).

## 1. Product vision

NELO is a small message panel behind the rear window of Georges' car,
facing the driver behind. It shows short, light, respectful messages and
animated smileys on a 1.8-inch TFT: thanks for letting him in, apologies,
humor, patience in traffic, winter warnings, urgent alerts. Control is by
four physical buttons on the display module and by an iPhone app over
Bluetooth LE (favorites, full catalog, custom text, voice filtering).

- It is a **proximity instrument** (red light, traffic jam, parking,
  let-in), not a highway sign. Expected readability: comfortable at 5 m,
  effort at 10 m, text out of reach at 20 m. A bigger screen later is an
  open option; smiley drawing is parametric relative to the viewport for
  exactly that reason.
- Readable in 2 seconds by the following driver. Short beats clever.
- Phone vision (Georges, 2026-12-21): he speaks, the message/emotion
  shows in near real time. Voice is a **filter by word** over preset
  buttons, not free transcription by default. Learning base: usage
  counters, "Plus populaires" on top, "Favoris" pinned, categories below;
  frequent free summaries proposed for addition. Big animated smiley
  buttons in the app, phrase in small type underneath; tap = clean
  animated display on the TFT.
- Original 7-step plan (approved by Georges 2026-12-20): (1) bench screen
  test, (2) buttons K1-K4, (3) message library, (4) real readability
  behind glass, (5) car power, (6) enclosure/mounting, (7) road test.
  Steps 1-3 are done and validated on hardware; BLE and the app were added
  2026-12-21/22; steps 4-7 are the final phase.
- Phase split (Georges' mandate, 2026-12-22): Petrică delivers a finished
  Phase 1 project and does everything herself (install, push, GitHub),
  involving Georges minimally, only if absolutely impossible otherwise.
  Antigravity then takes over the final phase/deployment with this
  document. Project name NELO and repository https://github.com/gpanu/NELO
  were created by Georges on 2026-12-22.
- **Status update, 2026-12-22 afternoon (supersedes older "pending"
  statements below where they conflict):** Phase 1 is pushed, the repo
  is **public by Georges' decision**, GitHub Pages is enabled (source:
  GitHub Actions), the web flasher is live at
  https://gpanu.github.io/NELO/web-flasher/, Firmware CI and Pages CI
  are green, and Georges flashed the ESP32-S3 himself via Arduino IDE
  and validated BLE pairing + protocol + M0/M31/X on real hardware
  ("ça marche"). iOS CI is the only CI not yet green (macOS runner
  capacity, then one compile fix; see section 11). The `.ipa` is not
  produced yet and the app is not installed on his iPhone.

## 2. Georges' decisions, red lines, and working rules

### Product decisions (his word, dated)

- Message tone (2026-12-21 evening): natural, authentic Reddit style,
  jovial Québec, memes and light slang; no formal/official French ("on
  est pas en politique"). Final triage by number on 2026-12-21 19:11 is
  final even where it overrides recommendations; apply exactly.
- **Red/blue fixed accent allowed; no strobe, no imitation of emergency
  lights** — "on est pas la police" (2026-12-21). Note: shipped design v4
  palette (black/white/yellow/amber) contains no red/blue at all, and the
  legality study recommends keeping it that way.
- Catalog indexes M0-M43 stable forever; append only, never reorder.
- Buttons always master, phone connected or not. Last explicit intent
  wins; no queue. Phone broadcasts immediately; buttons preview first.
- Sprint terms (2026-12-21): a time box with full authority is used in
  full iterating/critiquing with specialist agents, never finished early.
  Confirm the target before sprinting ("application" right after a
  hardware test meant the ESP32 code, not the simulation space).
- Installation deferred by Georges for the iOS app: "Je ferai ça après"
  (2026-12-22). Do not nag; keep next steps ready.
- Windows + iPhone, **no Mac** (corrected by Georges 2026-12-22). Free
  path first; TestFlight 99 USD/year only if he decides. Nothing
  purchased, no account enrolled, no parts ordered — anywhere in this
  project, ever, without his explicit go-ahead.
- Car install: reversible level 1 first, anti-projectile tether
  mandatory, ACC power not permanent, passenger operates while driving,
  no drilling before a successful road test.

### Red lines

- **Petrică's limit (set 2026-11-27): light and respectful messages
  only.** Help stops at abusive content aimed at other drivers. The one
  swear word in the catalog is a reaction, never aimed at anyone.
- No strobe / emergency-light imitation. No message imitating an official
  instruction beyond the two pending-decision warnings (M33/M41, section
  12).
- VCC = 3V3, never 5V. 5V pin stays empty. Explicit check before every
  power-up.
- Never contact a seller/broker/bank, never book or buy anything, without
  Georges' explicit authorization.
- Never attribute Georges' work to the assistant where third parties see
  it: "tu parles avec ma bouche et tu écris avec ma main" (2026-11-18) —
  when acting in his name, it is Georges who did it.
- No proactive messages between 23:00 and 06:00 local time; he sleeps.

### Working rules (how to work with Georges)

- **Never suppose** (demanded 2026-12-16): no conjecture/hypothesis handed
  back inside a "si..." clause. Search memory, search sources, or ask him
  directly. A deciding unknown gets one direct question.
- **Believe Georges' latest word** (2026-12-14): it outranks memory,
  notes, and hypotheses. In doubt ask, or ask for proof; never refuse
  help or contradict him on his own facts (his hardware, his photos, his
  coordinates govern; reconcile the photo with his coordinates, never the
  reverse).
- **Error-presentation procedure** (2026-12-14): after every assistant
  failure, present unprompted what went wrong, the right way to act, and
  do/don't. Never attribute an error to him before reading the source he
  flagged.
- Options as **single-column A/B blocks**, not wide tables (iPhone
  display). Short, direct answers. French by default with Georges;
  English in code/docs.
- **Commands alone in code blocks**, one gesture per numbered line, no
  arrows or comments on the same line: he pastes literally into his
  terminal (a pasted "-> http://localhost:8080" once broke a Compose
  command, 2026-11-01).
- Windows: after any winget install, require a **fresh PowerShell
  window** before diagnosing a missing command (PATH not refreshed in the
  old window; hit with Git, then Docker Desktop, 2026-10-31).
- Dummy-proof completeness for tutorials/copy blocks: complete as-is
  (pasted as-is, it compiles), every button click-tested in real
  conditions, no silent failure, exact hole/pin circled among duplicates,
  diagrams in his board's real orientation (2026-12-20/21 lessons).
- Wiring instructions: name both ends by label, count pins against
  columns, explicit VCC = 3V3 / GND = GND check, ESP32 pin in parentheses
  for every breadboard column (his request).
- Verify live in the real source before declaring anything good; say
  plainly what cannot be confirmed. Untested on his hardware = said so.

## 3. Exact hardware and wiring

| Part | Exact identity |
|---|---|
| Controller | ESP32-S3-DevKitC-1 **N16R8**, two USB-C, pins soldered. **Not a SuperMini** (misidentified 2026-12-20, corrected by photo). Received via AliExpress, delivered 2026-11-22. |
| Display | 1.8-inch TFT, **ST7735S**, SPI, 128x160 native, landscape **160x128**, buttons **K1-K4** on module. TFT, not OLED. |
| Prototype | Dupont wires, breadboard; LED strips and 9/12/19 V bench blocks exist in kit (bench only, never direct on ESP32/display). |
| Phone / computer | iPhone + Windows PC. No Mac. |

Display back silkscreen order: **K1 K2 K3 K4 BLK CS DC RST SDA SCL VCC
GND**. SDA/SCL are SPI (MOSI/SCK), not I2C. Buttons `INPUT_PULLUP`,
pressed = LOW, common return via display GND, no external resistors.

| Display | ESP32 | Breadboard (row B) | Final harness color |
|---|---|---|---|
| VCC | **3V3** | B40 | RED |
| GND | **GND** | B61 | BLACK |
| K1 | GPIO4 | B43 | WHITE |
| K2 | GPIO5 | B44 | GREY |
| K3 | GPIO6 | B45 | BROWN |
| K4 | GPIO14 | B59 | PINK |
| BLK | GPIO7 | B46 | ORANGE |
| RST | GPIO8 | B51 | VIOLET |
| DC | GPIO9 | B54 | TURQUOISE |
| CS | GPIO10 | B55 | BLUE |
| SDA | GPIO11 | B56 | GREEN |
| SCL | GPIO12 | B57 | YELLOW |
| — | **5V: EMPTY** | **B60: nothing** | — |

Breadboard map: ESP32 button-side header in row A, **A40 = 3V3 to
A61 = GND**, 22 pins; wires in row B as above. Validated by photo
2026-12-21. On the validated breadboard the wire colors still contain two
duplicates (red VCC + red K3; white K1 + white GND) — the final harness
color code above fixes both. GND must be black, always.

The 2026-12-21 inverted-list incident (VCC red given in B60 = 5V after
assuming A40 = GND; only Georges' photo prevented USB plug-in) is why the
explicit out-loud check exists: red leaves 3V3 (B40), black leaves GND
(B61), B60 visibly empty.

Final harness: 26 AWG flexible silicone, 12 colors, finished 15 cm/wire
(cut 18 cm), max 30 cm (SPI noise), equal lengths, labels both ends,
strain relief, VCC soldered last, JST-SM 12-way locking connector
recommended (option B) over direct soldering (option A); Molex Micro-Fit
3.0 12-way equivalent; plain Dupont refused in the car. Unpowered tests
before power: continuity, no-short, buttons; first power on bench USB.
No multimeter = no power-up. Kit inventory (closed 2026-12-20) has no
iron/multimeter/crimp tool/silicone wire/heat-shrink; tools owned outside
inventory unknown — ask before buying anything. Full detail:
`docs/wiring.md`.

## 4. Firmware architecture

Layout: `firmware/nelo/nelo.ino` + headers (smileys, fonts, catalog,
BLE). Arduino sketch, Adafruit GFX + Adafruit ST7735, NimBLE-Arduino
**2.6.1 pinned**, ESP32 core 3.3.x, board ESP32S3 Dev Module, Flash
16 MB, PSRAM OPI, USB CDC Enabled, Huge APP / 16 MB partition.

- **Rendering**: landscape 160x128, continuous animation about 50 fps,
  double buffering. Animations v2 validated 2026-12-21 23:22 — never
  degrade. Smiley v1 was functional then judged crude; v2 is the floor.
- **Design system v4** (after v3 judged non-uniform/non-ergonomic):
  strict grid, 4 colors (black, white, yellow, amber), type tiers
  22/18/15/12 pt, minimum capital 17 px, 6-block ring, uniform ergonomics
  judged as a system. Brightness DAY/DUSK/NIGHT = 255/140/64, persisted
  in NVS.
- **States**: home full/dimmed, preview, broadcast, rest (black, BLE
  alive), pairing window. Buttons preview then broadcast; phone broadcasts
  immediately. STOP (`X` / app dock) cuts to dimmed home then rest.
- **Sequences**: urgent = text 3.0 s -> smiley 0.9 s -> text 3.0 s;
  social = smiley 1.1 s -> text 2.4 s -> smiley 0.9 s -> text 2.4 s;
  night = single social cycle, urgent unchanged; smiley alone 2.5 s
  (1.8 s night); custom social text 4.0 s (3.0 s night).
- **Smileys**: 20 animated, parametric vector, viewport-relative
  coordinates. S0-S9 2D: WOW, CHOC, MDR, OUPS, POKER, BOSS, POUCE, SALUT,
  FRETTE, ALERTE. S10-S19 3D: WOW, CHOC, MDR, CHILL, COEUR, BOSS,
  ETOURDI, GO, PARTY, ALERTE. Every message has an associated smiley
  (2026-12-21 association).
- **BLE callback discipline**: callback touches neither screen, SPI, nor
  state machine; fixed buffer + flag; `loop()` processes at most one
  command per iteration. No `delay`, no Arduino `String` in the sketch.
- **Arduino IDE trap**: auto-generated prototypes at the top of the `.ino`
  break custom types declared below (real failure 2026-12-21). Types
  before functions; QA simulates prototype insertion.

### Catalog M0-M43 (stable forever, append only)

Phrase = Georges' exact product string. TFT = frozen uppercase rendering.
Level: 0 ordinary, 1 reminder, 2 alert.

| ID | Phrase (exact) | TFT lines | Block | Smiley | Level |
|---|---|---|---|---|---|
| M0 | gros merci | GROS / MERCI | Politesse | S6 2D POUCE | 0 |
| M1 | bonne route | BONNE / ROUTE | Politesse | S7 2D SALUT | 0 |
| M2 | je te laisse passer | JE TE / LAISSE / PASSER | Politesse | S7 2D SALUT | 0 |
| M3 | belle auto | BELLE / AUTO | Politesse | S5 2D BOSS | 0 |
| M4 | beau son | BEAU / SON | Politesse | S5 2D BOSS | 0 |
| M5 | c'est chill | C'EST / CHILL | Politesse | S6 2D POUCE | 0 |
| M6 | respect ! | RESPECT! | Politesse | S5 2D BOSS | 0 |
| M7 | my bad | MY BAD | Excuses | S3 2D OUPS | 0 |
| M8 | oups désolé | OUPS / DESOLE | Excuses | S3 2D OUPS | 0 |
| M9 | c'est ma faute | C'EST / MA / FAUTE | Excuses | S3 2D OUPS | 0 |
| M10 | sorry man | SORRY / MAN | Excuses | S3 2D OUPS | 0 |
| M11 | let's gooo | LET'S / GOOO | Humour | S0 2D WOW | 0 |
| M12 | enfin ! | ENFIN! | Humour | S0 2D WOW | 0 |
| M13 | skill issue | SKILL / ISSUE | Humour | S2 2D MDR | 0 |
| M14 | t'es un boss | T'ES UN / BOSS | Humour | S5 2D BOSS | 0 |
| M15 | bravo champion | BRAVO / CHAMPION | Humour | S0 2D WOW | 0 |
| M16 | tabarnak | TABARNAK | Humour | S1 2D CHOC | 0 |
| M17 | chilling | CHILLING | Humour | S13 3D CHILL | 0 |
| M18 | I am cruising | I AM / CRUISING | Humour | S13 3D CHILL | 0 |
| M19 | pas pressé | PAS / PRESSE | Patience | S13 3D CHILL | 0 |
| M20 | ça avance pas | CA / AVANCE / PAS | Patience | S4 2D POKER | 0 |
| M21 | ce sera pas long | CE SERA / PAS / LONG | Patience | S7 2D SALUT | 0 |
| M22 | j'attends moi aussi | J'ATTENDS / MOI AUSSI | Patience | S4 2D POKER | 0 |
| M23 | auto devant moi | AUTO / DEVANT / MOI | Patience | S4 2D POKER | 0 |
| M24 | on lâche pas | ON / LACHE / PAS | Patience | S17 3D GO | 0 |
| M25 | Maudit pont | MAUDIT / PONT | Patience | S2 2D MDR | 0 |
| M26 | on est-tu rendus ? | ON / EST-TU / RENDUS? | Patience | S4 2D POKER | 0 |
| M27 | patience mon grand | PATIENCE / MON / GRAND | Patience | S4 2D POKER | 0 |
| M28 | ça glisse en maudit | CA GLISSE / EN MAUDIT | Hiver | S8 2D FRETTE | 0 |
| M29 | nids de poule | NIDS DE / POULE | Hiver | S8 2D FRETTE | 0 |
| M30 | attache ta tuque | ATTACHE / TA / TUQUE | Hiver | S8 2D FRETTE | 0 |
| M31 | attention ! ralentis ! | ATTENTION! / RALENTIS! | Urgent | S9 2D ALERTE | 2 |
| M32 | TU AS UN FLAT ! | TU AS / UN / FLAT! | Urgent | S1 2D CHOC | 2 |
| M33 | police devant ! | POLICE / DEVANT! | Urgent | S9 2D ALERTE | 2 |
| M34 | allume tes lumières ! | ALLUME / TES / LUMIERES! | Urgent | S9 2D ALERTE | 1 |
| M35 | piéton devant | PIETON / DEVANT | Urgent | S9 2D ALERTE | 2 |
| M36 | cycliste devant | CYCLISTE / DEVANT | Urgent | S9 2D ALERTE | 2 |
| M37 | doucement | DOUCEMENT | Urgent | S8 2D FRETTE | 2 |
| M38 | ton clignotant ! | TON / CLIGNOTANT! | Urgent | S9 2D ALERTE | 1 |
| M39 | lâche ton cell ! | LACHE / TON / CELL! | Urgent | S9 2D ALERTE | 1 |
| M40 | véhicule sur la droite ! | VEHICULE / A DROITE! | Urgent | S9 2D ALERTE | 2 |
| M41 | radar devant | RADAR / DEVANT | Urgent | S9 2D ALERTE | 2 |
| M42 | accident devant | ACCIDENT / DEVANT | Urgent | S1 2D CHOC | 2 |
| M43 | regarde la route | REGARDE / LA / ROUTE | Urgent | S9 2D ALERTE | 1 |

Blocks for BLE `B0`-`B5`: B0 Politesse M0-M6, B1 Excuses M7-M10,
B2 Humour M11-M18, B3 Patience M19-M27, B4 Hiver M28-M30, B5 Urgent
M31-M43. Type tiers per message are frozen in firmware/app catalog data
(22/18/15/12 pt); regenerate app catalog from firmware, never hand-edit.
M33/M41 keep/remove is Georges' pending decision (section 12) — if removed,
indexes still never shift; discuss replacement vs tombstone with him.

## 5. BLE protocol v1 (full)

Advertised name **NELO** (renamed from PANNEAU-AUDI in Phase 1; UUIDs
unchanged). NimBLE-Arduino 2.6.1 pinned. Bonding + MITM + LE Secure
Connections; encrypted + authenticated characteristics; random 6-digit
passkey on the TFT per pairing; pair parked only (code faces rearward).

Pairing window: hold **K1+K4 2 s** (alone) to open, release at 2 s;
**5 s erases all bonds** (+ "Forget this device" on iPhone). Auto-window
60 s on first boot with no bond and after bond erase. Outside the window
no new pairing. Bonded phone reconnects alone. One phone at a time;
second rejected; unauthenticated connection cut after 15 s. Bonds
accumulate; 5 s combo erases all. Brightness persists across reboot.

| Element | UUID | Access |
|---|---|---|
| Service | `50414E4E-0001-4000-8000-00805F9B34FB` | — |
| CMD | `50414E4E-0002-4000-8000-00805F9B34FB` | write w/ response, enc+auth, 64 B max |
| STATE (ETAT) | `50414E4E-0003-4000-8000-00805F9B34FB` | read + notify, enc+auth |
| INFO | `50414E4E-0004-4000-8000-00805F9B34FB` | read, enc+auth |

INFO example: `NELO;fw=5.0;proto=1;cat=44;msg=44;smiley=20`.

Commands (UTF-8, one per write): `M0`-`M43` immediate broadcast;
`S0`-`S19` smiley alone; `T:<text>` custom social; `TS<n>:<text>` social
+ smiley; `TU:<text>` urgent (yellow brackets, text first);
`TUS<n>:<text>` urgent + smiley; `L0/L1/L2` brightness DAY/DUSK/NIGHT
persisted; `X` STOP; `A` full home/wake; `R` rest black (BLE alive);
`N/P` next/previous preview; `B0`-`B5` block jump; `?` state request.

Rate: one state command / 120 ms max except `X`, `R`, urgents
(`M31`-`M43`, `TU:`) always accepted; same command < 800 ms ignored
(`OK DOUBLON`). Rejected command changes nothing on screen.

Responses: notification on STATE, max 20 bytes (fits MTU 23): `OK M0`,
`OK T`, `OK DOUBLON`, `ERR INDEX`, `ERR FORMAT`, `ERR TEXTE_LONG`,
`ERR MOT_LONG`, `ERR CARACTERE`, `ERR TEXTE_VIDE`, `ERR TROP_LONG`,
`ERR TROP_VITE`, events `EVT BLE`, `EVT AUTH`, `EVT ETAT`. Detail read
from STATE, e.g.
`v=1;cat=44;etat=DIFFUSION;attenue=0;msg=-2;etape=TEXTE;lumin=0;ble=1;auth=1;pertes=0;texte=DESOLE CA GLISSE;lignes=DESOLE|CA|GLISSE;palier=0`
(`msg=-1` home, `msg=-2` custom). Wire tokens/field names are protocol;
do not translate.

Custom text: font knows `A-Z 0-9 ' ! ? -` + space; firmware normalizes
(uppercase, accents folded, `œ`->`OE`, curly apostrophe, punctuation
dropped, spaces merged); 1-32 chars after normalization, max 5 words, no
split word, no silent truncation; composed on v4 tiers, measured, 148 px
zone, max 3 lines.

On-screen: amber dot on the bar, home/preview only, never broadcast/rest;
solid = connected, outline = advertising; BLE OK/NON label on full home
only; no blinking. Accepted exposure: fixed name/address are scannable in
a parking lot; access stays pairing-protected; no personal data sent.

Reference test: the full 32-step nRF Connect procedure is in
`docs/ble-protocol.md`. Run it verbatim at first real pairing and record
heap (serial print at BLE init/auth), negotiated MTU, and every deviation.

## 6. iOS app architecture and voice logic

Layout: `ios/` NELO SwiftUI app, iOS 16+, zero external dependencies.
Wave 2 delivered 2026-12-22 ~01:11 (17 files, 5 tabs); installation
deferred by Georges. Structure: App entry/tabs; BLE protocol +
CoreBluetooth manager; Catalog (generated from firmware, never hand-edit);
Design system + TFT preview + smileys; Logic (normalization, similarity,
store); Voice (on-device fr-CA transcription); Views (5 screens + shared
components); unit tests for pure logic.

Features: guided connection with TFT code; catalog 44 in 6 blocks +
search; big animated smiley buttons, phrase in small type below; learning
base (counters, Plus populaires, Favoris pinned, categories); **STOP dock
huge and always visible**; custom text with TFT preview and normalized
echo before send; brightness control; exportable diagnostic journal;
protocol compliance to the letter (stable indexes, cadence, duplicates on
broadcasts only, OK/ERR/EVT, state re-read); app-side queue respecting
end of broadcast.

Voice: on-device fr-CA recognition -> normalization -> similarity/intent
search in the preset catalog with confidence -> grid filters/reorders,
matches first. Auto-send only at very high score **and** option enabled;
else tap-validate. Short summary fallback shown before send; word-for-word
only parked/passenger. This hybrid was Petrică's recommendation; Georges'
explicit mode choice (free brief / similarity / hybrid) was still pending
when built — confirm with him, do not presume. Passenger operates or
dictation parked; driver never manipulates the phone moving.

UI strings were built in French (Accueil, Messages, Voix, Smileys,
Réglages); Phase 1 code/docs are English. UI language FR vs EN is an open
question (section 12). Catalog strings are product content, exact either
way.

## 7. Installation / deployment plan (car)

Level 1 reversible first; level 2 permanent only after successful road
test. Nothing purchased; no measurements taken; no fuse number asserted.

**Power**: ACC-switched, not permanent (permanent = 1.2-1.9 Ah/day,
battery death in 1-3 weeks parked, worse in winter; plus BLE exposed
24/7). Calculated draw: about 0.8 W avg / 2.3 W prudent peak at 5 V
(0.16 A / 0.47 A); about 75 mA avg / 0.3 A peak at 12 V. Transport 12 V
rearward, convert near panel. Buck: 5 V, 2 A min continuous, 3 A
preferred, automotive wide input surviving 40 V+ (60 V class target),
reverse-polarity + TVS; unprotected LM2596/MP1584-class modules refused
permanently. Fuse 2 A within about 20 cm of source; 18 AWG out+back;
factory ground point only. Buck in shade/ventilated, not in the sun-baked
enclosure; 5 V lead < 0.5 m to board USB-C/5 V pin (display still fed
3V3 from board). Crank dip may reboot: benign by design, verify live.
Measure before permanent: 5 V at panel off/on; currents rest/DAY/NIGHT;
re-verify if peak > 0.6 A at 5 V. Level 1 power = quality USB car charger
+ short USB-C; check socket live-or-not with ignition off.

**Enclosure**: nominal 76.2 x 42.2 x 32 mm, foot 100 x 52 mm, about 56 mm
tall at 12 degrees — **no measured dimensions** (class values ESP32 about
69x28, TFT about 55x35, active about 35x28 mm). Cardboard 1:1 prototype
mandatory before printing: glass clearance, third brake light clear
(brake pressed), mirror field, aim at 5/10/20 m, button/USB access, sun
reflection, slam test. PETG default, ASA superior with enclosed printer,
**PLA disqualified** (55-60 C softening vs 60-75 C cabin), TPU caps/pads
optional, matte black, 2.4 mm walls, 25-40% gyroid, M3 heat-set inserts,
no front glass, passive vents, sun visor. Parametric OpenSCAD model
exists in the wave-3 sources; the delivered STL is clearance-only
(OpenSCAD was absent on the build machine; vents/holes undrilled). Final
part only after caliper measurements. Angle start 12 degrees, adjustable
0-25 indexed 0/8/16/25, vs horizontal not shelf; lowest possible; never
before the third brake light. Mount reversible (Dual Lock base) **plus
mandatory anti-projectile tether**; adhesive alone behind hot glass is
not crash retention; removal < 1 min, no trace. Buttons form a lateral
column facing glass (side TBD by module rotation); driving control is
BLE. Heat: shade/remove on long sun parking first summer until limits
known. Winter -30 C / freeze-thaw are design conditions.

**Final wiring**: section 3 table; option B JST-SM locking harness
recommended; VCC last; unpowered tests; bench USB first power; low sill
routing, **never roof/C-pillar (curtain airbag)**, never pinched in seals
or seat rails; rollback without trace for both levels.

**Legality Québec** (sourced reading 2026-12-22, not legal advice):
art. 439 no screen visible to driver directly/indirectly (night mirror
reflection is the hook — check it); art. 443.1 driver phone/screen ban,
red light is not parked (443.7), 300-600 $ + 5 points reported, passenger
operates; art. 239 + SAAQ flashing lights reserved (red/white emergency,
blue police), keep no-strobe soft fades and preferably the no-red/blue
palette, never mask/compete with tail/third brake lights; art. 442 no
view obstruction (low centered, photo from driver seat); art. 265/281.1
glass rules (front sides 70%+, rear glass outside that rule, clear
snow/frost/fog); rearward message screen itself is a grey zone, municipal
rules unverified; brief respectful broadcasts, back to black, quick
removal if an officer asks, no roadside argument. M33/M41 decision pending
Georges.

**Road-test protocol**: readability parked first (reader blind to message,
one variable at a time, read/effort/unreadable, M0 vs M31 extremes, sun /
overcast-dusk / night lit+dark / tint+fog-frost / one-lane offset, 5/10/20
m, real brightness 255/140/64). Then 7-step passenger road test: parked
confirm; quiet street real let-in thank-you; red-light dictated custom
text via passenger; highway passenger-only simulated M31 (text before
smiley); 1-min disconnect, buttons take over, reconnect no code; engine
start crank observation; annoyance journal in order before any new code —
that journal decides v6. Thresholds decided in advance in wave-3 protocol.

## 8. Validated on real hardware vs NEVER tested

### Validated on Georges' real hardware

| When | What |
|---|---|
| 2026-12-20 evening | Step 1 screen test success, photo-validated (landscape, colors, backlight). Upload COM4 after re-enumeration; RST press needed after upload. |
| 2026-12-20 | True identities: DevKitC-1 N16R8 (not SuperMini), ST7735S TFT K1-K4 (not OLED). |
| 2026-12-21 afternoon | 4-button breadboard wiring photo-validated, A40=3V3..A61=GND, B60 empty. |
| 2026-12-21 | 20-smiley test sketch functional on real TFT. |
| 2026-12-21 evening | Animations v1 functional, judged crude by Georges. |
| 2026-12-21 23:22 | **Animations v2 validated** ("annimations beaucoup mieux"). Baseline, never degrade. |
| 2026-12-21 | Text v3 judged non-uniform/non-ergonomic on hardware. |
| 2026-12-21 19:11 | Catalog triage final; red/blue fixed accent allowed, no strobe. |
| 2026-12-22 afternoon | **NELO firmware flashed by Georges himself** via Arduino IDE on his Windows laptop (NimBLE-Arduino 2.6.1 installed by him); TFT showed the pairing screen "APPARIAGE BLE / CONNECTE TON IPHONE" (photo). |
| 2026-12-22 afternoon | **BLE pairing + protocol validated on real hardware**: iPhone paired via nRF Connect with the TFT passkey; `?` answered `OK ETAT`; `M0` broadcast GROS MERCI on the TFT; `M31` alert and `X` stop work. Georges' words: "ça marche". |

### Proven off-board only

Design v4 QA **308/308**, 45-screen sheet, clip=0 (real code, faithful
stubs, IDE prototypes simulated). BLE v5 QA **381/381** per delivery
record (372/372 in two same-night documents — re-run and record fresh
count; see `docs/validation.md`). Smiley library simulation 2,780 calls
zero errors. Catalog firmware/app identical by script. iOS logic mirror
tests. Enclosure clearance STL (simplified). Power and readability
numbers are calculations, not measurements.

### NEVER tested (frank, updated 2026-12-22 afternoon)

BLE basics ARE now proven on real hardware (flash, pairing with TFT
passkey, `?`/`M0`/`M31`/`X`; see table above). Still untested: custom
text `T:`, brightness `L2`/`L0`, rest `R`, `M43`,
disconnect-during-broadcast, reconnect-without-code, negotiated MTU,
long write at MTU 23, free-heap reading, range behind glass/in cabin —
Georges said on 2026-12-22 that he wants to run these remaining tests
himself; do not take them from him, just record his results. Also still
untested: design v4 uniformity/ergonomics verdict and smiley-animation
verdict from Georges on the real TFT (his to give); iOS app
compile/install/pairing/voice on his iPhone (`.ipa` not yet produced,
section 11); every car item (power measurement, socket behavior,
dimensions, cardboard fit, readability behind tint, road test, crank,
heat soak); final harness/solder/crimps (do not exist); AltStore renewal
rhythm in real life; summer/winter endurance. Nothing purchased, nothing
installed in the car. The repo IS pushed and public (section 11).

## 9. Exact next steps — final phase, in order

Do not reorder without a reason recorded. Each step ends with evidence
(photo, log, journal entry) before the next is declared done.

1. **Repo live — DONE 2026-12-22**: Phase 1 pushed (cc7d083), repo made
   **public by Georges' decision**, GitHub Pages enabled (source:
   GitHub Actions), web flasher live at
   https://gpanu.github.io/NELO/web-flasher/. Firmware CI green (2m41),
   Pages CI green after the esptool underscore fix (ff80219, applied by
   Georges himself — see the workflow-write constraint in section 11).
   iOS CI not yet green (section 11); getting it green and producing
   the `.ipa` is the first final-phase task.
2. **Firmware on hardware — DONE 2026-12-22**: Georges flashed via the
   Arduino IDE fallback (NimBLE-Arduino **2.6.1 exactly**); pairing
   screen shown. Still his to give: design v4 uniformity/ergonomics
   verdict and smiley-animation verdict on the real TFT; buttons K1-K4
   and brightness cycle confirmation on the NELO build.
3. **BLE pairing, nRF Connect — CORE DONE 2026-12-22**: paired with TFT
   passkey, `?` -> `OK ETAT`, `M0` = GROS MERCI, `M31` and `X` work
   ("ça marche"). Remaining protocol tests Georges wants to run
   himself: custom text `T:`, brightness `L2`/`L0`, rest `R`, `M43`,
   disconnect-during-broadcast, reconnect-without-code. Record his
   results plus heap/MTU if he reads them; fix deviations before
   touching the app.
4. **iOS app installed**: cloud-build `.ipa`, AltStore install from
   Windows (section 10), pair from the app, run catalog/favorites/STOP/
   custom text/brightness, then voice in a parked car. Georges enters his
   own Apple credentials; nobody else does. Set the 7-day renewal reminder
   with him.
5. **Bench measurements**: currents rest/DAY/NIGHT; confirm
   `INPUT_PULLUP` behavior; close the QA count discrepancy by re-running
   harnesses.
6. **Caliper measurements + cardboard prototype**: fill the wave-3
   measurement list (boards, active area, button column side, shelf slope,
   third-brake-light position, string cable length); fit cardboard in the
   parked car; photo from driver seat; aim checks at 5/10/20 m.
7. **Level 1 car install**: reversible mount + tether, USB car charger on
   switched socket, socket behavior verified, night mirror-reflection
   check, brake-light check with brake pressed.
8. **Readability protocol** (parked, blind reader, all conditions), then
   adjust brightness/angle one variable at a time if thresholds miss.
9. **Passenger road test** (7 steps, section 7) + annoyance journal.
   Journal decides v6; no new code before it.
10. **Decisions checkpoint with Georges**: M33/M41 keep/remove, UI
    language, AltStore vs TestFlight, license, enclosure print (PETG/ASA,
    printer access), harness option A/B, tools owned vs buy list approval.
11. **Permanent install (level 2) only if** road test passed and Georges
    approves: final harness, buck + fuse + ACC source identified by manual
    + multimeter, low routing, printed enclosure, full rollback verified.
12. **Close-out**: update Tutoriel 101 with the real validated state (only
    after real tests — documenting untested steps repeats a 2026-12-20
    error), update validation/known-unknowns, tag the release.

## 10. Build / flash / install from Windows + iPhone, step by step

Commands for Georges: alone in code blocks, one gesture per numbered
line. Fresh PowerShell window after any winget install.

### Firmware (web flasher, primary — minimal involvement)

Georges' Windows laptop is paired with the assistant but offers **no
computer control and no file access**: nobody can drive his Arduino IDE
for him. The web flasher is live (2026-12-22) and is the primary path
for future versions; Georges used the IDE fallback for the first flash.
Full detail: `docs/flashing.md`.

How it works: `.github/workflows/pages.yml` compiles the pinned
firmware profile, merges bootloader/partitions/boot_app0/application
into one `nelo-merged.bin`, and deploys `web-flasher/` (ESP Web Tools
page + manifest, ESP32-S3, erase prompt on, Improv off) to GitHub
Pages. Enablement DONE 2026-12-22: repo public by Georges' decision,
Pages source = GitHub Actions, Pages CI green (2m24 re-run), flasher
live at https://gpanu.github.io/NELO/web-flasher/. No secrets in the
workflow; the merged binary is a build artifact, never committed. Web
Serial needs the https Pages URL (never `file://`) and Chrome/Edge on
Windows — Safari and the iPhone have no Web Serial. The page itself
has not yet been used to flash his board (first flash was Arduino
IDE); first web-flasher use is still to be validated.

Georges' exact gestures:

1. Safety check out loud: TFT VCC = 3V3, never 5V; GND = GND; 5V empty.
2. Plug the ESP32 in by USB-C (two ports: USB native, UART bridge —
   use whichever appears).
3. Open https://gpanu.github.io/NELO/web-flasher/ in Chrome.
4. Click Connect; pick the ESP32 port; click Connect in Chrome's list.
5. Click Install NELO; confirm; choose erase if asked; wait for
   completion without unplugging.
6. Home screen on the TFT = flashed. White-blue screen: press RST once.
7. No port: try the other USB-C port / a data cable; still nothing,
   hold BOOT while plugging in, release after 2 s, retry. Port busy:
   close Arduino IDE / serial monitor first.

### Firmware fallback (Arduino IDE, Windows)

1. Install Arduino IDE.
2. Sketch -> Include Library -> Manage Libraries.
3. Install **NimBLE-Arduino 2.6.1 exactly**.
4. Verify Adafruit GFX + Adafruit ST7735 installed.
5. ESP32 core 3.3.x. Board ESP32S3 Dev Module, Flash 16 MB, PSRAM OPI,
   USB CDC Enabled, Partition Huge APP / 16 MB.
6. Open `firmware/nelo/nelo.ino`, headers in same folder.
7. USB-C connect, select COM port, Upload.
8. White-blue screen after upload = download mode: press RST once
   (observed 2026-12-20; COM port may re-enumerate, COM3 -> COM4 then).

### iOS app (cloud compile + AltStore, no Mac)

Facts verified 2026-12-22. Free path first.

1. `ios.yml` (macOS runner) builds the unsigned `.ipa` artifact,
   simulator tests first, no Apple ID in CI. Repo is public, so macOS
   minutes are unlimited but runner capacity queues are real (section
   11). On failure, copy the full Actions log (especially `error:`
   lines) to the assistant — that is how it gets fixed without a Mac.
2. Download `PanneauAudi-ipa`/NELO `.ipa` artifact on Windows, unzip.
3. One-time AltStore setup: iTunes from Microsoft Store (official
   AltStore guide version), iCloud for Windows if the guide asks,
   AltServer from altstore.io run as administrator, iPhone USB unlocked +
   trust computer, Wi-Fi sync enabled in iTunes, iPhone Developer Mode on
   (Settings -> Privacy & Security; iOS 17.4+ for recent AltStore
   Classic), AltServer tray -> Install AltStore -> his iPhone, **Georges
   enters his Apple ID/password himself** (AltStore states it sends them
   only to Apple), trust developer profile (Settings -> General -> VPN &
   Device Management), sign in to AltStore with the same free account.
4. Install: get the `.ipa` onto the iPhone (Files / artifact download link
   opened on iPhone; no AirDrop from Windows), AltStore -> My Apps -> + ->
   pick `.ipa`, open NELO, accept Bluetooth/microphone/speech prompts.
5. Pair: hold K1+K4 2 s on the panel, enter the TFT 6-digit code.
6. Renewal: enable Remote AltServer at setup; Refresh All in AltStore
   before day 7; weekly reminder (e.g. Sunday). Expired app: refresh
   first, **never delete** — data survives refresh. Max 3 sideloaded apps
   including AltStore.
7. Alternatives, honestly: SideStore (same 7-day/3-app limits, no-PC
   renewal via local VPN, more fragile in 2026; plan B if AltStore fails
   or iOS < 17.4). TestFlight (99 USD/year developer account, 90-day
   builds, internal test without review; only if weekly renewal becomes a
   real irritant; Georges decides, nothing enrolled). Safari Web Bluetooth
   does not exist on iPhone; the Web Bluetooth page is Chrome only.
   nRF Connect remains the immediate fallback controller.
8. If something breaks: app Settings -> diagnostic journal -> Share, send
   the journal; CI failure: full Actions log.

## 11. Repository / CI setup

- Repo: https://github.com/gpanu/NELO (Georges created it 2026-12-22).
  **Pushed and PUBLIC since 2026-12-22, by Georges' decision** (free
  GitHub Pages requires public; he chose public over paid/private).
  GitHub Pages enabled, source GitHub Actions; flasher live at
  https://gpanu.github.io/NELO/web-flasher/. Catalog, this handoff and
  the firmware binary are therefore world-readable/downloadable — keep
  secrets and personal data out, always.
- **CI state, 2026-12-22 afternoon**: Firmware #1 green (2m41). Pages:
  #1 failed at the esptool merge step (`--flash-mode` dashes rejected by
  esptool 4.9.0, underscores required); Georges applied the 3-option fix
  himself (ff80219); re-run green (2m24, deploy included). iOS: attempt
  1 never acquired a macOS runner (GitHub capacity, infra, no step ran);
  attempt 2 reached compilation and failed on
  `continuation.summary` (must be `resume`) in
  `ios/NELO/Voice/Transcription.swift`, fixed and pushed as eaea3e6;
  iOS #2 queued since 13:41 EST waiting for a macOS runner. `.ipa` not
  yet produced; app not installed on his iPhone; AltStore path is
  section 10.
- **Workflow-write constraint (proven 2026-12-22)**: the Muse GitHub
  app cannot write `.github/workflows/` (403 "Resource not accessible
  by integration", proven twice). Any workflow creation/change needs
  Georges to paste the file content himself in the GitHub web editor;
  loading the exact content into his paired HOME-PC clipboard works and
  keeps his effort to paste + commit, one file at a time. Non-workflow
  files push normally via the connector.
- Layout: `firmware/nelo/nelo.ino` + headers; `ios/` SwiftUI app;
  `web-flasher/` ESP Web Tools page + manifest (primary flashing path,
  section 10); `.github/workflows/firmware.yml` + `ios.yml` +
  `pages.yml` (build, merge, deploy flasher to GitHub Pages — enabled
  and green 2026-12-22); `docs/` including
  `docs/flashing.md`; this handoff; `README.md`; `LICENSE.md`
  placeholder; `.gitignore` covering Arduino/PlatformIO, Xcode, macOS,
  Windows, secrets.
- CI rules: firmware compile with NimBLE-Arduino 2.6.1 pinned and the
  section 10 board settings; iOS compile + simulator tests on macOS
  runner, unsigned `.ipa` artifact, **no Apple credentials in CI, no
  secrets in repo**. QA harnesses (308/308 v4, BLE harness) stay green
  unchanged as non-regression; copy harnesses forward, never weaken them
  to pass.
- Catalog single source of truth: firmware table; app catalog generated
  from it and verified identical by script. Index stability is a CI-worthy
  invariant.
- No personal data or secrets anywhere in the repo: no phone, address,
  VIN, credentials, tokens. Check before every push.

## 12. Risks and open questions for Georges

### Risks (summary; detail section 7)

Projectile in crash (tether mandatory, residual accepted knowingly);
level-2 short/fire (fuse at source, level 1 avoids it); curtain airbag
(low routing only); third brake light / rear visibility (cardboard hard
stop); distraction both drivers (passenger-only, short messages, no
strobe); Québec heat/cold (material, shade/remove first summer, -30 C
design); battery drain (ACC, measured); legality grey zone (brief,
respectful, removable); BLE exposure in parking lots (accepted, pairing
protected); AltStore renewal lapsing (reminder, never delete expired app);
Dupont vibration failure if prototype wiring lingers in the car (final
harness before regular use).

### Open questions — ask Georges, do not suppose

1. UI string language: French (as built) or English (Phase 1 code/docs)?
   Catalog strings stay exact either way.
2. License choice for the repo (placeholder until he decides; all rights
   reserved meanwhile).
3. POLICE DEVANT (M33) / RADAR DEVANT (M41): keep or remove, with the
   legality notes in front of him?
4. Measured dimensions (caliper list) — needed before enclosure print.
5. Tools owned outside inventory: soldering iron, multimeter, crimp tool,
   caliper, printer access (enclosed?) — before any buy list.
6. AltStore 7-day renewal vs TestFlight 99 USD/year?
7. Voice mode confirmation: hybrid similarity-first as built, or another
   mode? Auto-send on/off and confidence bar?
8. Harness option A (solder) vs B (JST locking, recommended)?
9. Enclosure color: all matte black, or light-grey top/visor for heat?
10. Bigger screen later / LED complement: still wanted after readability
    results?
(Resolved 2026-12-22, do not re-ask: repo visibility = public by
Georges' decision, Pages enabled, flasher live; repo selected/pushed.)

## 13. Definition of done — final phase

The final phase is done when all of the following are evidenced, not
asserted:

- [x] Repo pushed and public, Pages enabled, flasher live; Firmware and
      Pages CI green (2026-12-22). iOS CI green still pending (runner
      queue after eaea3e6 fix).
- [x] Firmware uploaded on Georges' board by Georges (Arduino IDE,
      2026-12-22); pairing screen shown. Still open: home/buttons/
      brightness confirmation and design v4 + smiley verdicts from
      Georges on the real TFT.
- [ ] BLE pairing proven with nRF Connect — core done 2026-12-22
      (passkey, `?`, `M0`, `M31`, `X`); remaining protocol tests are
      Georges' to run himself (section 9 step 3); pairing from the iOS
      app, heap/MTU, disconnect/reconnect still open; buttons master
      throughout.
- [ ] iOS app installed on Georges' iPhone, paired, favorites/popular/
      STOP/custom text/voice used parked; renewal path proven once
      (refresh before day 7) or TestFlight chosen by Georges.
- [ ] Measurements closed: currents, dimensions, socket behavior, button
      electricals; known-unknowns updated, contradictions resolved.
- [ ] Level 1 install fitted with tether; third brake light and mirror
      checks photo-documented; readability protocol passed at decided
      thresholds (or brightness/angle adjusted and re-passed).
- [ ] Passenger road test completed; annoyance journal written; v6 scope
      decided from it.
- [ ] Georges' decisions recorded: M33/M41, UI language, license,
      AltStore/TestFlight, harness option, enclosure material/color.
- [ ] If level 2 done: fused ACC power measured, low routing, printed
      enclosure from measured dimensions, rollback verified without trace.
- [ ] Tutoriel 101 and docs updated to the real validated state; release
      tagged; no personal data/secrets in repo (checked).
