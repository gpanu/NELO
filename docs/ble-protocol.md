# NELO — Bluetooth LE protocol v1

Firmware BLE v5, carried into Phase 1 unchanged except the advertised
device name: **PANNEAU-AUDI -> NELO** (Phase 1 rename; all UUIDs
unchanged). This document is the full English specification of the
protocol as designed and QA-tested off-board on 2026-12-22. It has
**never run on Georges' real hardware or iPhone yet** — first real pairing
is a final-phase step.

Design principles:

- The phone has already chosen (favorite, voice): broadcast immediately,
  no preview. The buttons search: preview is kept.
- Last explicit intent wins. No message queue.
- A rejected command changes nothing on screen.
- **Buttons are always master**, phone connected or not.

## Stack and pairing

- Library: **NimBLE-Arduino 2.6.1, pinned exactly**. Other versions are
  untested. ESP32 Arduino core 3.3.x recommended with it.
- Security: bonding + MITM + LE Secure Connections. Characteristics are
  encrypted and authenticated. The 6-digit passkey is random per pairing
  and shown on the TFT. Pair only while parked: the code faces rearward.
- Pairing window: physical only. Hold **K1 + K4 together 2 seconds**
  (alone, without K2/K3) to open the window; release at 2 seconds. The
  screen shows pairing progress during the combo. Hold **5 seconds** to
  erase all bonds (screen shows the erase confirmation); also use
  "Forget this device" in iPhone Bluetooth settings, or pairing fails in
  a loop.
- First boot with no bond: the window opens automatically for 60 seconds.
  After a bond erase, it reopens automatically for 60 seconds. Outside the
  window, no new pairing is possible.
- An already-bonded phone reconnects by itself, no code. One phone at a
  time: a second is rejected, and an unauthenticated connection is cut
  after 15 seconds. Bonds accumulate if several phones pair over time;
  K1+K4 for 5 seconds erases them all.
- No personal data is sent. The advertised name NELO is visible in a
  parking lot; that is accepted so Georges can find it, access stays
  protected by pairing. Accepted counterpart: fixed name and stable
  address make the panel detectable by a BLE scanner in a parking lot.
- Brightness choice survives reboot (NVS): left in NIGHT in the evening,
  it restarts in NIGHT next day; K4 long-press or `L0` returns to DAY.

## GATT

| Element | UUID | Access |
|---|---|---|
| Advertised device | `NELO` | scan by service UUID |
| Service | `50414E4E-0001-4000-8000-00805F9B34FB` | — |
| CMD | `50414E4E-0002-4000-8000-00805F9B34FB` | write with response, encrypted + authenticated, 64 bytes max |
| STATE | `50414E4E-0003-4000-8000-00805F9B34FB` | read + notifications, encrypted + authenticated |
| INFO | `50414E4E-0004-4000-8000-00805F9B34FB` | read, encrypted + authenticated |

INFO returns, for example:
`NELO;fw=5.0;proto=1;cat=44;msg=44;smiley=20`
(Phase 1 name; in the pre-rename firmware this string began
`PANNEAU-AUDI;...`.)

Characteristic names in the original French design were CMD / ETAT / INFO;
STATE is ETAT. Wire behavior is identical.

## Commands (UTF-8 text, one per write)

| Command | Effect |
|---|---|
| `M0` … `M43` | Catalog message, immediate broadcast (full block sequence) |
| `S0` … `S19` | Smiley alone, 2.5 s (1.8 s at night). S0-S9 = 2D, S10-S19 = 3D, same order: WOW, CHOC, MDR, OUPS/CHILL, POKER/COEUR, BOSS, POUCE/ETOURDI, SALUT/GO, FRETTE/PARTY, ALERTE |
| `T:<text>` | Custom social text, white, 4.0 s (3.0 s at night) |
| `TS<n>:<text>` | Social text with smiley n, full social sequence |
| `TU:<text>` | Urgent text, yellow + corner brackets, text -> alert smiley -> text |
| `TUS<n>:<text>` | Urgent text with chosen smiley |
| `L0` `L1` `L2` | Absolute brightness DAY / DUSK / NIGHT, persisted across reboot |
| `X` | STOP: cuts preview/broadcast, dimmed home, then rest |
| `A` | Full home screen, wakes from rest |
| `R` | Immediate rest, black screen, BLE stays active |
| `N` / `P` | Next / previous in preview, like K2/K1 |
| `B0` … `B5` | Block jump in preview: Politesse, Excuses, Humour, Patience, Hiver, Urgent |
| `?` | Request state, no screen effect |

Blocks: B0 = M0-M6, B1 = M7-M10, B2 = M11-M18, B3 = M19-M27,
B4 = M28-M30, B5 = M31-M43. M0 is the big-thank-you message, M31 the
attention/slow-down alert, M43 the watch-the-road reminder. Full catalog
with exact strings: see `ANTIGRAVITY_HANDOFF.md`.

**Catalog rule: indexes M0-M43 are stable forever. Append at the end,
never reorder** — otherwise app favorites point at the wrong message
after an update.

Rate limits: one state command per 120 ms maximum, except `X`, `R`, and
urgents (`M31`-`M43`, `TU:`), always accepted. The same command repeated
within 800 ms is ignored (`OK DOUBLON`).

## Responses

Short notification on STATE, 20 bytes maximum, fits even at MTU 23:
`OK M0`, `OK T`, `OK DOUBLON`, `ERR INDEX`, `ERR FORMAT`,
`ERR TEXTE_LONG`, `ERR MOT_LONG`, `ERR CARACTERE`, `ERR TEXTE_VIDE`,
`ERR TROP_LONG`, `ERR TROP_VITE`, and spontaneous events `EVT BLE`,
`EVT AUTH`, `EVT ETAT` (buttons, end of broadcast, brightness by K4).
These response tokens are wire protocol; they are not translated.

Full detail is **read** from STATE after the notification:

```text
v=1;cat=44;etat=DIFFUSION;attenue=0;msg=0;etape=SMILEY;lumin=0;ble=1;auth=1;pertes=0;texte=;lignes=||;palier=-1
v=1;cat=44;etat=DIFFUSION;attenue=0;msg=-2;etape=TEXTE;lumin=0;ble=1;auth=1;pertes=0;texte=DESOLE CA GLISSE;lignes=DESOLE|CA|GLISSE;palier=0
```

`msg=-1` home, `msg=-2` custom broadcast. The `texte=` + `lignes=` +
`palier=` echo shows exactly what was displayed after normalization.
Field names (`etat`, `attenue`, `etape`, `lumin`, `auth`, `pertes`,
`texte`, `lignes`, `palier`) are wire protocol and stay as-is.
`auth=1` once the connection is authenticated; `pertes` counts
rate-limited/dropped commands. The iOS parser ignores unknown keys.

## Custom text

The panel font knows only `A-Z 0-9 ' ! ? -` and space. The firmware
normalizes: uppercase, accents folded (the example in the state echo
above), `œ` -> `OE`, curly apostrophe -> `'`, unsupported punctuation
removed, spaces merged. Limits: **1 to 32 characters after normalization,
5 words maximum**, no word split, never silent truncation. Automatic
composition on the v4 type tiers 22/18/15/12 pt, really measured, 148 px
zone, 3 lines maximum.

## On-screen indication

Amber dot aligned on the bar, home and preview only, never during a
broadcast, never at rest: solid = connected, outline = advertising.
Short BLE OK / BLE NON label on the full home screen only. No blinking.

## Reference test with nRF Connect (iPhone), gesture by gesture

"WRITE a value" means, on the connected device screen:

1. Tap the write icon right of characteristic `...0002`.
2. Tap the value field.
3. Erase the old text.
4. Type the exact value.
5. Tap WRITE.
6. Close the write panel.

Preparation and pairing:

1. Power the panel.
2. Check the home screen; if black, press K4 once.
3. If the screen shows the pairing window, it is already open.
4. Otherwise hold K1 and K4 together 2 seconds, then release.
5. Check the pairing prompt on screen.
6. Unlock the iPhone, Bluetooth on.
7. Open nRF Connect, Scanner tab.
8. Tap CONNECT right of NELO.
9. Expand service `50414E4E-0001-...`.
10. Enable notifications on characteristic `...0003`.
11. Read characteristic `...0003`.
12. WRITE `?`: reading `...0003` must trigger the code request; the panel
    screen shows the 6-digit code.
13. Type those 6 digits on the iPhone when asked.
14. Check the solid amber dot right of the bar, on the home screen.
15. Read `...0003`: it contains `etat=ACCUEIL` and `ble=1`.

Basic commands:

16. WRITE `M0`: thumb, big-thank-you text, thumb, text, no preview.
17. During the broadcast, WRITE `X`: cut clean, dimmed home.
18. Press K4 for the full home screen.
19. WRITE `M31`: urgent alert, yellow corner brackets first.
20. WRITE `S6`: thumb alone, about 2.5 s.
21. WRITE a custom text with accents (see state echo example): displayed
    normalized, accents folded.
22. Read `...0003`: it contains the normalized `texte=` echo.
23. WRITE an urgent custom text (`TU:` prefix): yellow brackets, text
    first.
24. WRITE `L2`: 1-segment gauge, NIGHT, dark screen.
25. WRITE `M0`: a single cycle, night mode.
26. WRITE `L0`: DAY, full brightness.
27. WRITE `N`: preview of block B0 item 1/7, broadcast after 650 ms.
28. WRITE `M44`: ERR INDEX notification, screen unchanged.
29. WRITE `R`: immediate black screen.
30. WRITE `M43`: wake, watch-the-road message.
31. WRITE `M0`, then DISCONNECT during the broadcast: it still completes
    in full.
32. Reconnect: no code asked, solid dot, state re-read coherent, no
    message rebroadcast.

Exact byte values if the keyboard autocorrects: `?` = `3F`,
`M0` = `4D 30`, `M31` = `4D 33 31`, `X` = `58`, `L0` = `4C 30`,
`T:MERCI` = `54 3A 4D 45 52 43 49`. Write as type Text, write type
Request, not Command.

## Honest limits — unproven without Georges' hardware

Real iOS pairing, negotiated MTU, long write at MTU 23, free heap after
connection (printed on the serial port at BLE init and at authentication —
record it at first test), range behind the rear window and inside the
cabin.
