# NELO — wiring

Exact hardware and wiring. Sources: breadboard wiring validated by photo
on 2026-12-21; final 12-color code from the wave-3 definitive wiring study
(2026-12-22). Nothing here is supposed: if a value is not in this file,
measure it or ask Georges.

## Hardware

| Part | Exact identity |
|---|---|
| Controller board | ESP32-S3-DevKitC-1, **N16R8** (16 MB flash, 8 MB PSRAM), two USB-C ports, header pins soldered. **Not a SuperMini** — that misidentification was made on 2026-12-20 and corrected by Georges' photo. |
| Display module | 1.8-inch color TFT, **ST7735S** controller, SPI, 128x160 native, used in landscape **160x128** (`setRotation(1)`), buttons **K1-K4** integrated on the module. It is a TFT, not an OLED. |
| Prototype wiring | Dupont wires + breadboard (prototype only; vibrations will unseat Dupont in a car). |
| Bench power | USB-C to the board. Bench supply blocks (9/12/19 V) exist in Georges' kit — table use only, **never** 12 V or 19 V directly on the ESP32 or the display. |

Display module back, silkscreen order (12 pins):
**K1 K2 K3 K4 BLK CS DC RST SDA SCL VCC GND**.

Note on names: SDA/SCL here are SPI, not I2C. SDA = MOSI data (GPIO11),
SCL = SCK clock (GPIO12).

Buttons use `INPUT_PULLUP` in firmware; pressed = LOW. No external
resistors. The buttons' common return goes through the display board GND,
as on the validated breadboard.

## The rule that does not negotiate

> **Display VCC = ESP32 3V3. Only. Never 5V.**
> **Display GND = ESP32 GND.**
> The ESP32 5V pin (B60 on the breadboard) stays **EMPTY**. No wire, ever.
> It is the one that can kill the display.

Explicit check before every power-up, out loud:

1. Red wire: it leaves from 3V3 (B40). Not from 5V (B60).
2. Black wire: it leaves from GND (B61).
3. B60 (5V): nothing on it. Visibly empty.

History, so it never repeats: on 2026-12-21 two inverted column lists were
given (red VCC in B60 = 5V, white GND in B40 = 3V3) after assuming
A40 = GND. Only Georges' confusion and photo prevented plugging in USB.
Rule since then: name both ends by their labels, count pins against
columns, explicit VCC = 3V3 / GND = GND check before any column list, and
reconcile the photo with Georges' coordinates — never the reverse.

## Signal table

| Display pin | ESP32 pin | Function |
|---|---|---|
| VCC | **3V3** | Display power, 3.3 V only |
| GND | **GND** | Ground |
| SCL | GPIO12 | SPI clock (SCK) |
| SDA | GPIO11 | SPI data (MOSI) |
| CS | GPIO10 | SPI chip select |
| DC | GPIO9 | Data/command |
| RST | GPIO8 | Display reset |
| BLK | GPIO7 | Backlight (PWM brightness) |
| K1 | GPIO4 | Button K1 |
| K2 | GPIO5 | Button K2 |
| K3 | GPIO6 | Button K3 |
| K4 | GPIO14 | Button K4 |

## Breadboard map (validated by photo, 2026-12-21)

The ESP32 button-side header row is plugged into breadboard row A from
**A40 = 3V3** to **A61 = GND** — 22 pins. Wires sit in row B:

| Position | Function | Wire color on the validated breadboard |
|---|---|---|
| B40 | 3V3 -> display VCC | red |
| B43 | GPIO4 -> K1 | white |
| B44 | GPIO5 -> K2 | black |
| B45 | GPIO6 -> K3 | red (duplicate — fix in final wiring) |
| B46 | GPIO7 -> BLK | orange |
| B51 | GPIO8 -> RST | grey |
| B54 | GPIO9 -> DC | mauve |
| B55 | GPIO10 -> CS | blue |
| B56 | GPIO11 -> SDA | green |
| B57 | GPIO12 -> SCL | yellow |
| B59 | GPIO14 -> K4 | brown |
| B60 | **5V — NOTHING** | — |
| B61 | GND -> display GND | white (duplicate — fix in final wiring) |

Two duplicates to eliminate in the permanent harness: two red wires
(VCC and K3), two white wires (K1 and GND). GND in white is dangerous;
GND must be black, always.

When giving Georges wiring instructions, write the ESP32 pin in parentheses
for every column (his request, 2026-12-21).

## Final harness: 12 wires, 12 colors, zero duplicates

Wave-3 definitive color code (2026-12-22), for the permanent car harness.
Wire: flexible silicone stranded **26 AWG** (0.14 mm2), 12-color kit.
Finished length 15 cm per wire if the boards sit within 10 cm of each
other (cut 18 cm); absolute maximum 30 cm — beyond that the SPI lines pick
up noise. All wires equal length. The USB-C power cable is separate from
the display harness and may be longer.

| # | Display function | ESP32 | Breadboard position | Final color |
|---|---|---|---|---|
| 1 | VCC | **3V3** | B40 | **RED** |
| 2 | GND | **GND** | B61 | **BLACK** |
| 3 | K1 | GPIO4 | B43 | **WHITE** |
| 4 | K2 | GPIO5 | B44 | **GREY** |
| 5 | K3 | GPIO6 | B45 | **BROWN** |
| 6 | K4 | GPIO14 | B59 | **PINK** |
| 7 | BLK | GPIO7 | B46 | **ORANGE** |
| 8 | RST | GPIO8 | B51 | **VIOLET** |
| 9 | DC | GPIO9 | B54 | **TURQUOISE** |
| 10 | CS | GPIO10 | B55 | **BLUE** |
| 11 | SDA (MOSI) | GPIO11 | B56 | **GREEN** |
| 12 | SCL (SCK) | GPIO12 | B57 | **YELLOW** |

Memory logic: red = 3V3 power, black = GND (universal convention);
buttons K1-K4 = neutral/warm colors (white, grey, brown, pink);
SPI display = orange, violet, turquoise, blue, green, yellow.
If a 12-color kit lacks turquoise or pink, substitute the kit's free color
and correct this table in pencil **before** cutting. Never two identical
wires.

Construction options (wave 3, Georges chooses; nothing purchased):

- **Option A** — direct soldering + heat-shrink on every joint.
- **Option B (recommended)** — crimped locking harness: JST-SM 12-way
  locking connector mid-harness, soldered pigtails at both boards.
  Equivalent: Molex Micro-Fit 3.0 12-way. Plain Dupont is refused for the
  car version: no lock, vibration walks it out.

Soldering order and safety: VCC red (3V3) is soldered **last**. Label both
ends of every wire (function + GPIO). Strain relief at the enclosure
(P-clip). Before any power: continuity wire by wire, no-short check,
button check unpowered, then the explicit VCC = 3V3 / GND = GND / B60
empty control. First power-up of the permanent harness is on the bench
over USB, never first in the car. No multimeter = no power-up.

Tools/parts status: Georges' inventoried kit (closed 2026-12-20) contains
Dupont wires, breadboard, perfboard, resistors, 9/12/19 V blocks — but no
soldering iron, no multimeter, no crimp tool, no silicone wire, no
heat-shrink. Whether he owns an iron/multimeter outside the inventory is
an open question for Georges. Nothing has been purchased.
