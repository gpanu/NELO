# NELO firmware

ESP32-S3 firmware for the NELO rear-window message panel:
44 catalog messages, 20 animated smileys, 4 physical buttons,
and Bluetooth LE control from the phone (protocol v1).

## Hardware

- Board: **ESP32-S3-DevKitC-1 N16R8** (16 MB flash, 8 MB OPI
  PSRAM, two USB-C ports). Not a SuperMini.
- Display: 1.8" TFT, **ST7735S**, 128x160, used in landscape
  (160x128), SPI, with integrated buttons K1-K4.
- Verified breadboard layout: ESP32 row A40 (3V3) to A61 (GND),
  22 pins, wires in row B.

### Wiring (verified on photo - do not change)

| Signal | ESP32 pin | Breadboard |
|---|---|---|
| TFT VCC | **3V3** | B40 |
| TFT GND | GND | B61 |
| TFT SCL | GPIO12 | B57 |
| TFT SDA | GPIO11 | B56 |
| TFT CS | GPIO10 | B55 |
| TFT DC | GPIO9 | B54 |
| TFT RST | GPIO8 | B51 |
| TFT BLK | GPIO7 | B46 |
| Button K1 | GPIO4 | B43 |
| Button K2 | GPIO5 | B44 |
| Button K3 | GPIO6 | B45 |
| Button K4 | GPIO14 | B59 |

> **SAFETY: TFT VCC goes to 3V3, NEVER to 5V.** The 5V pin
> (B60) stays empty. Before plugging in USB, check out loud:
> VCC = 3V3, GND = GND, B60 (5V) empty.

Buttons are `INPUT_PULLUP`, pressed = LOW, 30 ms debounce.
Buttons are always in charge, phone connected or not.

## Files

- `nelo/nelo.ino` - main sketch (state machine, rendering, BLE)
- `nelo/smileys.h` - 10 2D + 10 3D continuous-time smileys
  (v2 animations, validated on the real TFT)
- `nelo/nelo-fonts.h` - v4 subset fonts (generated, do not
  edit by hand)
- `nelo/sketch.yaml` - pinned arduino-cli build profile
  (must live in the sketch folder for arduino-cli to find it)
- `BUILD_EVIDENCE.md` - toolchain versions and compile results

All code, identifiers and comments are in English. The message
catalog strings, on-screen labels and BLE wire-protocol tokens
are user-chosen product content / a frozen interface, kept
exactly as chosen - do not translate them. Catalog indexes
M0-M43 are stable forever: append, never reorder.

### Arduino IDE auto-prototype trap (read before editing)

The Arduino IDE auto-generates function prototypes and inserts
them near the top of the `.ino`. Any custom type used in a
function signature must therefore be declared **before** the
`#include` lines and before any function - that is why
`enum class State`, `enum class Block` and `struct BleEvent`
sit at the very top of `nelo.ino`, above the includes.
Moving them down breaks the build with errors like
`'State' was not declared in this scope`, even though plain
g++ would accept the file. Keep new types up there too.

## Build

Pinned toolchain (see `BUILD_EVIDENCE.md` for the exact
verified versions):

- Arduino ESP32 core **3.3.13** (3.3.x series)
- **NimBLE-Arduino 2.6.1 exactly** - do not update blindly,
  the API already broke between 1.x and 2.x
- Adafruit GFX Library 1.13.0
- Adafruit ST7735 and ST7789 Library 1.12.0
  (plus its Adafruit BusIO dependency)

Board settings (ESP32S3 Dev Module):

- Flash Size: **16MB**
- PSRAM: **OPI PSRAM**
- USB CDC On Boot: **Enabled**
- Partition Scheme: **Huge APP** (or another 16 MB scheme)

### With arduino-cli (reproducible, pinned)

From the repository root:

```
arduino-cli compile --profile nelo firmware/nelo
```

The profile in `nelo/sketch.yaml` pins the platform, board options
and library versions and downloads them on first use.

### With the Arduino IDE (Windows)

1. Install the ESP32 core 3.3.x (Boards Manager, "esp32" by
   Espressif Systems).
2. Sketch > Include Library > Manage Libraries: install
   **NimBLE-Arduino version 2.6.1 exactly**, Adafruit GFX
   Library, and Adafruit ST7735 and ST7789 Library.
3. Open `firmware/nelo/nelo.ino` (keep `smileys.h` and
   `nelo-fonts.h` in the same `nelo` folder).
4. Tools > Board: **ESP32S3 Dev Module**.
5. Tools > Flash Size: **16MB (128Mb)**.
6. Tools > PSRAM: **OPI PSRAM**.
7. Tools > USB CDC On Boot: **Enabled**.
8. Tools > Partition Scheme: **Huge APP (3MB No OTA/1MB SPIFFS)**
   or another 16 MB scheme.
9. Tools > Port: pick the board's COM port (it can change
   number between plugs; if upload fails, re-check the port).
10. Upload. If the screen stays white/blue after upload, the
    board is still in download mode: press RST once.

## Bluetooth LE

- Advertised name: **NELO** (renamed from PANNEAU-AUDI in
  Phase 1; UUIDs unchanged).
- Service `50414E4E-0001-4000-8000-00805F9B34FB`
  - CMD `...0002` write with response, encrypted +
    authenticated, 64 bytes max
  - State `...0003` read + notify, encrypted + authenticated
  - Info `...0004` read, encrypted + authenticated, returns
    e.g. `NELO;fw=5.0;proto=1;cat=44;msg=44;smiley=20`
- Security: bonding + MITM + LE Secure Connections, random
  6-digit code shown on the TFT at each pairing, physical
  pairing window only, one phone at a time, no personal data.
- Pairing: automatic 60 s window on the very first startup
  with no bond; afterwards hold **K1+K4 together 2 s** to open
  the window, **5 s** to erase all bonds (also "Forget This
  Device" on the iPhone, or pairing loops). Pair only while
  parked: the code faces the rear. Outside the window no new
  pairing is possible; an already-bonded phone reconnects
  with no code. An unauthenticated connection is dropped
  after 15 s.

### Commands (UTF-8 text, one per write)

| Command | Effect |
|---|---|
| `M0` ... `M43` | Catalog message, immediate broadcast |
| `S0` ... `S19` | Smiley only, 2.5 s (1.8 s at night). S0-S9 = 2D, S10-S19 = 3D |
| `T:<text>` | Custom social text, white, 4.0 s (3.0 s night) |
| `TS<n>:<text>` | Social text with smiley n |
| `TU:<text>` | Urgent text, yellow + corner brackets |
| `TUS<n>:<text>` | Urgent text with chosen smiley |
| `L0` `L1` `L2` | Absolute brightness day/dusk/night, remembered across reboot |
| `X` | STOP: cut preview/broadcast, dimmed home then rest |
| `A` | Full BONJOUR home, wakes from rest |
| `R` | Immediate rest, black screen, BLE stays up |
| `N` / `P` | Next / previous preview, like K2/K1 |
| `B0` ... `B5` | Block jump in preview |
| `?` | Ask for state, no screen effect |

Blocks: B0 = M0-M6, B1 = M7-M10, B2 = M11-M18, B3 = M19-M27,
B4 = M28-M30, B5 = M31-M43.

Rate limit: one state command per 120 ms max, except `X`, `R`
and urgents (`M31`-`M43`, `TU:`), always accepted. The same
broadcast command repeated within 800 ms is ignored
(`OK DOUBLON`). Replies are short notifications (20 bytes
max, fits MTU 23): `OK M0`, `OK T`, `OK DOUBLON`,
`ERR INDEX`, `ERR FORMAT`, `ERR TEXTE_LONG`, `ERR MOT_LONG`,
`ERR CARACTERE`, `ERR TEXTE_VIDE`, `ERR TROP_LONG`,
`ERR TROP_VITE`, plus spontaneous `EVT BLE`, `EVT AUTH`,
`EVT ETAT`. The full state is then read from the State
characteristic, e.g.
`v=1;cat=44;etat=DIFFUSION;attenue=0;msg=0;etape=SMILEY;lumin=0;ble=1;auth=1;pertes=0;texte=;lignes=||;palier=-1`.
These wire tokens are protocol v1 and stay as-is.

Custom text: the panel font knows `A-Z 0-9 ' ! ? -` and
space. The firmware normalizes (uppercase, accents folded,
curly apostrophe folded, missing punctuation removed, spaces
merged). Limits: 1-32 characters after normalization, 5 words
max, no word ever cut, no silent truncation.

On screen: amber dot aligned with the bar, home and preview
only, never during a broadcast, never at rest: filled =
connected, outline = advertising. Brief BLE OK / BLE NON
label on full home only. No blinking. Red/blue fixed accent
is allowed in smileys; **no strobe, ever**.

### Pairing test with nRF Connect (iPhone)

"WRITE a value" means, on the connected device screen:
tap the write icon right of characteristic `...0002`, tap
the value field, erase the old text, type the exact value,
tap WRITE, close the write panel. Write type: Text, write
Request (not Command).

1. Power the panel. Check BONJOUR on screen; if black, press
   K4 once.
2. If the screen shows APPARIAGE BLE, the window is open.
   Otherwise hold K1 and K4 together for 2 seconds, release.
3. Check APPARIAGE BLE / CONNECTE TON IPHONE on screen.
4. Unlock the iPhone, Bluetooth on, open nRF Connect,
   Scanner tab.
5. Tap CONNECT right of **NELO**.
6. Expand service `50414E4E-0001-...`.
7. Enable notifications on characteristic `...0003`.
8. Read characteristic `...0003`.
9. WRITE `?`: reading `...0003` triggers the code request;
   the panel shows CODE BLE and 6 digits.
10. Type those 6 digits on the iPhone when asked.
11. Check the filled amber dot right of the bar, at home.
12. Read `...0003`: it contains `etat=ACCUEIL` and `ble=1`.
13. WRITE `M0`: thumb, GROS MERCI, thumb, GROS MERCI, no
    preview.
14. During the broadcast, WRITE `X`: cut clean, dimmed
    BONJOUR. Press K4 for full home.
15. WRITE `M31`: ATTENTION! RALENTIS! yellow brackets first.
16. WRITE `S6`: thumb alone for about 2.5 s.
17. WRITE `T:désolé ça glisse`: DESOLE CA GLISSE displayed;
    read `...0003`, it contains `texte=DESOLE CA GLISSE`.
18. WRITE `TU:ATTENTION GLACE`: yellow brackets, text first.
19. WRITE `L2`: 1-segment gauge, NUIT, dark screen.
    WRITE `M0`: single cycle, night mode. WRITE `L0`: JOUR.
20. WRITE `N`: preview POLITESSE 1/7, broadcast after 650 ms.
21. WRITE `M44`: ERR INDEX notification, screen unchanged.
22. WRITE `R`: immediate black screen. WRITE `M43`: wakes,
    REGARDE LA ROUTE.
23. WRITE `M0`, then DISCONNECT mid-broadcast: it still
    finishes in full. Reconnect: no code asked, filled dot,
    coherent state, nothing re-broadcast.

Exact bytes if autocorrect interferes: `?` = `3F`,
`M0` = `4D 30`, `M31` = `4D 33 31`, `X` = `58`,
`L0` = `4C 30`, `T:MERCI` = `54 3A 4D 45 52 43 49`.

## Honest limits

The radio path has never run on real hardware yet: real iOS
pairing, negotiated MTU, long reads at MTU 23, free heap
after connection (printed on serial at BLE init and at
authentication - note it at first test), and range behind
the rear window are all unproven until the first bench test.
Brightness survives reboot: left in NUIT at night, it boots
in NUIT the next day; long K4 or `L0` returns to JOUR. The
fixed advertised name and stable address make the panel
findable by a BLE scanner in a parking lot; access stays
protected by pairing.
