# NELO — hardware installation in the car (summary)

Summary of the wave-3 installation studies (2026-12-22): power, enclosure
and mounting, definitive wiring, readability and road test, install guide,
adversarial safety critique. **Nothing has been purchased, no dimensions
have been measured, nothing is installed.** This is a plan with numbers,
not a result. Full detail lives in the handoff
(`ANTIGRAVITY_HANDOFF.md`).

## Governing decisions

- **Reversible level 1 first**: quality USB car charger on a switched 12 V
  socket, reversible mount on the rear parcel shelf, **anti-projectile
  tether mandatory**, no drilling, no permanent wiring. Permanent wired
  level 2 only after a successful passenger road test.
- **ACC-switched power, not permanent**: the panel lives when the car
  lives. Zero overnight drain, zero BLE surface 24/7 in a parking lot.
- **Passenger operates everything** while driving; Georges drives and
  touches nothing. Pairing and button use while parked only.
- No purchase, no external contact, no in-car wiring without Georges'
  explicit go-ahead. No fuse number for his car is asserted anywhere:
  identify the circuit in the car manual and prove it with a multimeter.

## Power (calculated, not measured)

- Average draw estimated about 0.8 W on the 5 V side (about 0.16 A);
  prudent peak about 2.3 W (0.47 A at 5 V): ESP32-S3 worst case 355 mA +
  TFT module 90 mA + misc 20 mA on the 3.3 V side, linear regulator so
  5 V current is about the same. "< 1 W" is true on average, false at
  peak.
- On the 12 V side: about **75 mA average, about 0.3 A sustained peak**
  (buck efficiency 0.85-0.92 assumed).
- Permanent (always-on) power would cost about **1.2 to 1.9 Ah per day**
  (about 1.8 Ah/day in the summary figure) — enough to kill an aging
  battery in 1-3 weeks parked, especially in a Québec winter. Hence ACC.
- Transport 12 V to the rear, convert to 5 V near the panel; never the
  reverse (voltage drop over about 4 m is negligible at 12 V, ruinous at
  5 V).
- Buck specification: 5 V output, **2 A continuous minimum, 3 A
  preferred**, wide automotive input, must survive 40 V and more
  (load-dump transients; design target survival 60 V class), reverse
  polarity protection, TVS. Generic unprotected mini buck modules
  (LM2596 / MP1584 class) are refused for permanent installation.
- **Fuse 2 A** (mini blade) within about 20 cm of the source; **18 AWG**
  (0.82 mm2) wire out and back; ground on a factory ground point (body
  bolt provided for it), never a trim screw, never directly on the battery
  negative terminal.
- Buck placement: near the panel but in shade and ventilated (under the
  parcel shelf / in the trunk), not inside the black enclosure in the sun
  behind the glass. Short 5 V cable (< 0.5 m) to the ESP32 USB-C or 5 V
  pin. Note: the display VCC still comes from the ESP32 3V3 pin — see
  [wiring.md](wiring.md); the 5 V feeds the board, never the display.
- Crank voltage dip may reboot the panel: firmware restarts alone to home,
  brightness restored from NVS, BLE bonds kept. Benign, to verify in the
  road test (start the engine with the panel on, observe).
- Still to measure with a multimeter before permanent install: 5 V at the
  panel engine off/on; current at rest (black screen, BLE active);
  current broadcasting at DAY brightness; current at NIGHT. If measured
  peak exceeds 0.6 A at 5 V, re-verify fuse/buck margins.
- First road test power: quality USB car charger in the 12 V socket +
  short USB-C cable. Check whether the socket stays live with ignition
  off. Power bank is test-only. The car's built-in USB port is not the
  plan.

## Enclosure and mounting (nominal, unmeasured)

- **No dimension of Georges' hardware has been measured.** Class values
  used: ESP32 about 69x28 mm, TFT module about 55x35 mm, active area about
  35x28 mm. Nominal enclosure **76.2 x 42.2 x 32 mm** on a **100 x 52 mm**
  foot, total height about 56 mm at 12 degrees tilt. These numbers serve
  the cardboard prototype and the clearance STL only. **Do not print the
  final part before the caliper measurement list is filled in.**
- Cardboard/foam prototype at 1:1 first — mandatory, ten minutes. Check:
  no contact with the glass, **does not cover the third brake light**
  (test with brake pressed), rear-view mirror field from the driver seat,
  aim at a following driver's eyes at 5/10/20 m, button and USB-C access,
  sun reflections, no sliding when doors/trunk slam.
- Material: **PLA disqualified** (softens about 55-60 C; a closed cabin
  behind glass reaches 60-75 C in a Québec summer). **PETG default**
  (glass transition about 80 C); **ASA superior** if an enclosed printer
  is available (about 100 C, UV-stable; ventilate styrene fumes). ABS
  possible but UV-degrades. TPU for button caps and foot pads if
  available. Matte black front; light-grey top/visor is a heat option for
  Georges to decide. Walls 2.4 mm, 25-40% gyroid infill, M3 heat-set
  inserts, rounded outer corners, no glass in front of the screen (zero
  added reflection, zero local greenhouse), passive convection vents
  bottom -> top -> rear, sun visor above the window.
- Angle: start at **12 degrees** tilt (screen aiming slightly up, at the
  following driver's eyes, not the sky), adjustable 0-25 degrees, indexed
  0/8/16/25. What counts is screen angle vs horizontal, not vs the shelf;
  measure shelf slope and compensate. As low as possible on the shelf.
  Never in front of the third brake light; avoid the mirror axis if a
  slight lateral offset fixes it without hurting readability.
- Mount: reversible only. Recommended base: industrial hook-and-loop /
  Dual Lock under the foot, **plus the mandatory anti-projectile tether**
  (adhesive alone behind hot glass is not a crash retention). Suction
  cups, clamp, and ballast-only were compared and are weaker. Removal in
  under a minute, no trace. Buttons end up in a lateral column facing the
  glass in landscape: reachable parked or by the passenger turning around,
  with caps protruding about 3.5 mm; while driving, BLE commands. Which
  side the column falls on depends on the module's real rotation
  direction — confirm at measurement time.
- Heat/cold: never leave the panel in full sun parked before knowing its
  limit; first summer, remove or shade on long parking, watch for reboots
  and discoloration. Winter: -30 C and freeze-thaw with condensation are
  design conditions, not surprises.

## Definitive wiring

12 wires, 12 colors, zero duplicates; JST-SM 12-way locking harness
recommended (option B) over direct soldering (option A); VCC red soldered
last; continuity / no-short / button tests unpowered before any power;
first power on the bench over USB. Full table: [wiring.md](wiring.md).
Dupont wires are prototype only — vibration unseats them, it is a matter
of time.

## Cable routing

Low path along the door sill. **Never along the roof or C-pillar: curtain
airbag.** Never pinched in a door seal or seat rail. Short clean ground.
The panel must not hinder the third brake light, rear visibility, or
defroster. Full rollback procedure exists for both levels (remove without
trace); level 1 rollback is trivial by design.

## Readability and road test (protocol, not results)

Expected physics: comfortable at 5 m (large tiers), effort at 10 m, text
out of reach at 20 m. Reference messages: M0 (22 pt, largest) and M31
(12 pt, urgent, smallest tier) — if M31 passes, the catalog passes on
size; if M0 fails, nothing passes.

Readability protocol: parked, one person behind who does **not** know the
message in advance, one variable at a time, score read / read with effort
/ unreadable. Conditions in order: full sun day; overcast and dusk; night
lit street and dark street (check no dazzle, single social cycle); tinted
glass + partial fog/frost; one-lane offset angle, read within 2 seconds.
Brightness values under test are the real 255/140/64.

Road test, passenger mandatory, 7 steps: (1) parked, M0 / X / urgent
custom text, person behind confirms reading and timing; (2) quiet street,
passenger sends the big-thank-you after a real let-in, Georges judges
whether the gesture feels natural; (3) red light, short custom text
dictated to the passenger; (4) highway, passenger only, simulated M31 —
urgent text must read before the smiley; (5) voluntary disconnect for
1 minute, buttons take over, reconnection without code; (6) engine start
with panel on (crank dip); (7) annoyance journal on return, in order,
before any new code — that journal decides v6. Success/failure thresholds
are decided in advance in the wave-3 protocol.

## Québec legality notes (sourced reading, not legal advice)

From the wave-3 study of 2026-12-22. No definitive legal opinion; a
binding answer needs a lawyer or a written SAAQ reply.

- **Art. 439 CSR**: no screen the driver can see directly **or
  indirectly**. The panel faces rearward; the risk is a legible reflection
  in the center mirror or rear glass at night. Night reflection check is
  a compliance check, not comfort. Fix angle/visor before driving if the
  message reads in the mirror.
- **Art. 443.1 CSR**: driver may not use a phone / portable device /
  display screen, except hands-free or a fixed screen showing only
  driving-useful information. A red light is not "legally parked"
  (art. 443.7). Reported sanctions: 300-600 $ fine, 5 demerit points.
  Consequence: passenger operates everything; the app cannot be "used" by
  the driver while moving to send social messages; voice hands-free is at
  best a grey piste, passenger remains the clean path.
- **Art. 239 CSR + SAAQ**: flashing/rotating lights forbidden outside
  authorized vehicles; red/white flashing = emergency, blue = police
  only. Current panel (fixed text per cycle, soft fades, white/yellow/
  amber, no strobe) is not obviously a "flashing light", but rapid
  red/blue alternation would be the worst case. Georges allows a fixed
  red/blue accent; the shipped palette has none and keeping it that way
  is the safest choice. Never let cycles resemble flashing: states about
  1 s or more, soft transitions. Do not mask or compete with tail lights
  / third brake light; night brightness low.
- **Art. 442 CSR**: no object obstructing the driver's view. Low, centered
  position; document with a photo from the driver seat.
- **Art. 265 / 281.1, SAAQ**: front side windows at least 70% light
  transmission; rear side windows and rear glass are not under the 70%
  rule; all glass must be free of visibility-hindering matter (clear
  snow/frost/fog before driving, panel or not).
- **Grey zone**: no Québec text found that specifically authorizes or
  forbids a small rearward message screen on a passenger car; municipal
  display/advertising rules not verified. Reduce exposure: light
  respectful messages only, short broadcast then back to black, nothing
  permanently lit, quick removal if an officer asks — without arguing at
  the roadside.
- **POLICE DEVANT / RADAR DEVANT** (M33, M41): warnings between road
  users, not impersonation of authority, but the messages most likely to
  attract an officer's attention. **Decision pending Georges**, in full
  knowledge. Do not remove or keep them by assumption.

## Top risks (adversarial critique, wave 3)

1. Projectile in a crash / emergency braking — critical severity, only
   partial mitigation with a reversible mount. Minimal weight, mechanical
   reversible retention, tether mandatory, never adhesive alone behind hot
   glass. Residual risk to accept knowingly.
2. Short circuit / fire at wired level 2 — critical, low probability with
   fuse near source and clean routing; level 1 removes almost all of it.
3. Curtain airbags — critical, low probability with a low visible route;
   never hide cable in a pillar/roof without knowing what is behind it.
4. Third brake light / rear visibility — high; cardboard prototype and a
   hard stop point are the strong mitigation.
5. Distraction (Georges and the following driver) — high; passenger
   operation, short light messages, no strobe.
6. Summer heat / winter cold — high probability in Québec, medium
   severity; ventilation, right material, removal on long sun parking the
   first summer.
7. Drained battery — high probability on permanent power, low on ACC.
   Measure before deciding; firm recommendation for ACC.

Overall verdict of the critique: reasonably safe at reversible level 1
with light mechanical retention, ACC power, third brake light clear, and
passenger-only operation. Level 2 adds electrical, warranty, and airbag
risk without adding function; it is justified only by installation
cleanliness, after a successful road test, accepting the written
residuals. No risk above is an automatic reason to abandon; each is a
reason not to improvise.
