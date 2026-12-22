/*
  NELO - Messages + smileys + Bluetooth LE (firmware v5, Phase 1)
  ESP32-S3-DevKitC-1 N16R8 + ST7735S TFT, landscape 160x128.

  FILES - keep them in the SAME folder:
    nelo.ino       (this file)
    smileys.h      (the 20 animated smileys)
    nelo-fonts.h   (v4 subset fonts)
  Arduino IDE: open the "nelo" folder's nelo.ino and upload.
  Libraries (Arduino Library Manager): Adafruit GFX Library,
  Adafruit ST7735 and ST7789 Library, and NimBLE-Arduino
  version 2.6.1 EXACTLY (do not update blindly: the API already
  broke between 1.x and 2.x). Partition scheme: "Huge APP" or a
  16 MB scheme (N16R8 board). Board: ESP32S3 Dev Module,
  Flash Size 16MB, PSRAM OPI, USB CDC On Boot Enabled.
  See firmware/README.md for the full build/flash procedure.

  Bluetooth: the panel advertises as "NELO". First pairing:
  automatic 60 s window on the first startup with no bond,
  afterwards hold K1+K4 together for 2 s. The 6-digit code
  shows on the TFT; enter it on the iPhone. Holding K1+K4 for
  5 s erases all bonds (also "Forget This Device" on the
  iPhone). Full protocol and nRF Connect test steps:
  firmware/README.md. Catalog rule: indexes M0-M43 are stable
  forever; append at the end, never reorder (app favorites).

  Navigation (ring of 6 blocks, home = anchor). Inside a block,
  K2 moves forward 1/N -> N/N, K1 moves back; the counter
  always climbs in the K2 direction, Urgent block included
  (ATTENTION! RALENTIS! 1/13 -> ... -> REGARDE LA ROUTE 13/13
  -> home):
    K1 (GPIO4)  = previous message. From home, the first press
                  gives REGARDE LA ROUTE (13/13, end of Urgent).
    K2 (GPIO5)  = next message. From home, the first press
                  gives GROS MERCI (Politeness), then Apologies,
                  Humor, Patience, Winter, Urgent.
    Hold K1/K2  = scrolling (repeat after 450 ms, 220 ms six
                  times, then 180 ms, with a 300 ms notch when
                  crossing into another block).
    K3 (GPIO6)  = jump to next block; long press (0.5 s) =
                  previous block, at that block's remembered
                  position (first message the first time).
                  Works everywhere, home included.
                  FAST URGENT ACCESS: long K3 from home gives
                  ATTENTION! RALENTIS! directly.
    K4 (GPIO14) = short press: back home (cancels a running
                  broadcast); from home, re-broadcasts the last
                  message through the preview, never directly.
                  Long press: brightness JOUR -> CREPUSCULE ->
                  NUIT -> JOUR, without losing the current
                  message. Long threshold is 0.5 s, raised to
                  0.7 s during a broadcast: a short K4 (< 0.7 s)
                  during a broadcast always cancels, never
                  changes brightness by accident. While K3/K4
                  is held, an amber bar at the bottom fills up
                  to the threshold (immediate feedback, 50 fps).

  Navigation: every press first shows a PREVIEW (amber header
  "BLOCK n/N", message one tier below its broadcast size,
  12 pt floor; if the tier does not step down, the preview is
  centered like the broadcast, no jump). With no press, the
  broadcast starts on its own after 350 ms (Urgent block) or
  650 ms (other blocks):
    Urgent block: text 3.0 s, smiley 0.9 s, text 3.0 s;
    other blocks: smiley 1.1 s, text 2.4 s, smiley 0.9 s,
    text 2.4 s.
  Night mode (64): a single social cycle (smiley, text), but
  urgent keeps text -> smiley -> text (never end on a lone
  smiley).
  Home: BONJOUR + bar; the button help (2 lines) shows only
  for the first 10 seconds after startup, then a clean home.
  End of broadcast: dimmed home without help for 5 s, then
  black screen (rest); full home with no press for 60 s, then
  rest. At rest, K1/K2/K3 wake AND act; K4 wakes to home
  only, with no other action.

  v4 visual system (direction B, strict grid):
    pure black background, 4 colors only (black, white, yellow,
    amber), no red/blue, no strobe. White text normally, yellow
    for attention (reminders + alerts). Fixed amber accent bar
    (56 px, y=106) at levels 0-1, 4 amber corner brackets at
    level 2 (alerts). Type tiers 22/18/15/12 pt, minimum cap
    height 17 px, text zone x 6..153, block centered on y=52.
    Each message's line breaks and tier are frozen in the table
    below (computed offline): no layout search at runtime.

  Verified wiring: SCL GPIO12, SDA GPIO11, CS GPIO10,
  DC GPIO9, RST GPIO8, BLK GPIO7, VCC 3V3 ONLY (never 5V).
  Buttons INPUT_PULLUP, pressed = LOW, 30 ms debounce.

  File layout, by section:
    1. Configuration and design system (named constants)
    2. Messages           the frozen 44-message table
    3. Buttons            debounce, short/long presses
    4. Display            double buffer, no flicker
    5. Rendering          fixed grid, fades
    6. State machine      home / preview / broadcast / rest
    7. Bluetooth LE       protocol v1, pairing, custom text
    8. setup() and loop() nothing blocking

  LANGUAGE NOTE: all code, identifiers and comments are in
  English. The message catalog strings, the on-screen labels
  and the BLE wire-protocol tokens are user-chosen product
  content / a frozen interface and are kept EXACTLY as chosen;
  do not translate them (see section 2 and firmware/README.md).
*/

// Types declared BEFORE the #include lines: the Arduino IDE
// auto-generates function prototypes and inserts them near the top
// of the sketch, so these types must already exist by then,
// otherwise compilation fails with "'State' was not declared".
enum class State { Home, Preview, BroadcastSmiley, BroadcastText,
                  Rest };
enum class Block { Politeness, Apologies, Humor, Patience, Winter,
                  Urgent };
struct Message;
struct Button;
struct BlockInfo;
// BLE event copied by the callbacks (host task) and handled
// in loop(): fixed-size POD, no pointers.
struct BleEvent {
  uint8_t type;       // 0 command, 1 connected, 2 disconnected,
                      // 3 authenticated, 4 code to display,
                      // 5 authentication failed
  uint16_t handle;
  uint8_t length;
  uint8_t data[64];
  uint32_t value;    // pairing code / disconnect reason
};

#include <Adafruit_GFX.h>
#include <Adafruit_ST7735.h>
#include <SPI.h>
#include <stdint.h>
#include <string.h>
#include <math.h>
#include <NimBLEDevice.h>
#include <Preferences.h>
#include <esp_random.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include "nelo-fonts.h"
#include "smileys.h"

// ============================================================
// 1. CONFIGURATION AND DESIGN SYSTEM
// ============================================================

// TFT display (verified wiring, do not change)
static const uint8_t TFT_SCL = 12;
static const uint8_t TFT_SDA = 11;
static const uint8_t TFT_CS  = 10;
static const uint8_t TFT_DC  = 9;
static const uint8_t TFT_RST = 8;
static const uint8_t TFT_BLK = 7;

// Buttons K1 to K4
static const uint8_t BTN_K1 = 4;
static const uint8_t BTN_K2 = 5;
static const uint8_t BTN_K3 = 6;
static const uint8_t BTN_K4 = 14;

// Landscape display (rotation 1)
static const int16_t SCREEN_W = 160;
static const int16_t SCREEN_H = 128;

// Frame rate: 50 frames/second.
static const uint32_t FRAME_INTERVAL_MS = 20;   // 1000 / 50

// v4 palette: 4 colors, nothing else.
static const uint16_t COLOR_BACKGROUND = 0x0000;            // pure black
static const uint16_t COLOR_TEXT_NORMAL = 0xFFFF; // white
static const uint16_t COLOR_TEXT_ATTENTION = 0xFFE0; // yellow
static const uint16_t COLOR_ACCENT = 0xFD20;          // amber

// Strict grid: 6 px margin everywhere, fixed text zone, optical
// center of the text block, accent bar always in the same
// place, alert corner brackets in the corners.
static const int16_t SCREEN_MARGIN = 6;
static const int16_t TEXT_ZONE_X = SCREEN_MARGIN;              // 6
static const int16_t TEXT_ZONE_WIDTH =
    SCREEN_W - 2 * SCREEN_MARGIN;                                // 148
static const int16_t BLOCK_CENTER_Y = 52;      // broadcast
static const int16_t PREVIEW_CENTER_Y = 58;    // preview, one tier down
// Preview with no tier step-down (12 pt messages): same center
// as the broadcast, no 6 px jump when it starts.
static const int16_t PREVIEW_CENTER_NO_STEP_DOWN_Y = BLOCK_CENTER_Y;
static const int16_t BAR_WIDTH = 56;
static const int16_t BAR_X = (SCREEN_W - BAR_WIDTH) / 2; // 52
static const int16_t BAR_Y = 106;
static const int16_t BAR_H_LEVEL_0 = 4;
static const int16_t BAR_H_LEVEL_1 = 6;
static const int16_t CORNER_INSET = 3;
static const int16_t CORNER_THICKNESS = 3;
static const int16_t CORNER_ARM = 18;

// UI (preview header, home help): fixed positions, discreet
// amber. The 17 px floor applies to messages, not to this
// help text read up close.
// Preview header: ink roughly y 5..16 (12 px cap height),
// at least 7 px above the tallest text block
// (15 pt/3-line preview: top at y=23; 12 pt/3 lines centered
// on 52: top at y=24).
static const int16_t PREVIEW_HEADER_BASE_Y = 16;
// Home help: 2 lines of 7 pt condensed, baselines 82 and
// 95; help bottom at y=95, bar at y=106: 11 px gap.
static const int16_t HOME_HELP_BASE_Y = 82;
static const int16_t HOME_HELP_LINE_SPACING = 13;
// K3/K4 press progress bar (visual feedback): amber strip at
// the bottom of the screen that fills up to the threshold.
static const int16_t PROGRESS_X = SCREEN_MARGIN;             // 6
static const int16_t PROGRESS_Y = 120;
static const int16_t PROGRESS_WIDTH = TEXT_ZONE_WIDTH;  // 148
static const int16_t PROGRESS_H = 4;

// Type tiers: index 0..3 = 22/18/15/12 pt.
// Cap heights measured on the shipped glyphs; line spacings
// from the design system. Max block 88 px (3 lines at 18 pt = 85).
static const GFXfont *FONTS[4] = {
  &Nelo22, &Nelo18, &Nelo15, &Nelo12,
};
static const int16_t CAP_HEIGHTS[4] = {30, 25, 21, 17};
static const int16_t LINE_SPACINGS[4] = {37, 30, 25, 20};
static const uint8_t HOME_TIER = 2;  // BONJOUR in 15 pt condensed
// (134 px, 13 px margins; in normal 15 pt BONJOUR is 148 px,
// only 6 px margins)

// Preview and broadcast durations (ms). Shorter urgent preview:
// the message goes out fast, cancelling stays possible.
static const uint32_t PREVIEW_URGENT_MS = 350;
static const uint32_t PREVIEW_SOCIAL_MS = 650;
static const uint32_t URGENT_TEXT_MS = 3000;
static const uint32_t URGENT_SMILEY_MS = 900;
static const uint32_t SOCIAL_SMILEY_1_MS = 1100;
static const uint32_t SOCIAL_TEXT_MS = 2400;
static const uint32_t SOCIAL_SMILEY_2_MS = 900;

// Fades: text entry with no vertical movement, starting at
// 200/255; smiley fade never below 110/255 (never a black
// dip between phases).
static const uint32_t TEXT_ENTRY_MS = 180;
static const uint8_t TEXT_ENTRY_START = 200;
static const uint32_t SMILEY_FADE_MS = 160;
static const uint8_t SMILEY_FADE_FLOOR = 110;

// Home: button help only right after startup, brief dimmed
// home after a broadcast, full home longer with no press,
// then black-screen rest in both cases.
static const uint32_t HOME_HELP_MS = 10000;
static const uint32_t HOME_DIMMED_MS = 5000;
static const uint32_t HOME_FULL_MS = 60000;
static const uint8_t HOME_DIMMED_FACTOR = 115;

// Buttons: debounce, long press, hold-to-scroll.
static const uint32_t DEBOUNCE_MS = 30;
static const uint32_t LONG_PRESS_MS = 500;
// K4 long-press threshold during a broadcast: longer, so the
// "stop" gesture (short) never turns into brightness.
static const uint32_t LONG_PRESS_K4_BROADCAST_MS = 700;
static const uint32_t SCROLL_FIRST_MS = 450;
static const uint32_t SCROLL_SLOW_MS = 220;
static const int SCROLL_SLOW_STEPS = 6;
static const uint32_t SCROLL_FAST_MS = 180;  // floor
static const uint32_t BLOCK_NOTCH_MS = 300;

// Brightness: day -> dusk -> night -> day, smooth ramp, brief
// non-blocking confirmation. Night (64) = a single cycle.
static const uint8_t BRIGHTNESS_LEVELS[3] = {255, 140, 64};
static const char *BRIGHTNESS_NAMES[3] = {
  "JOUR", "CREPUSCULE", "NUIT",
};
static const uint32_t BRIGHTNESS_RAMP_MS = 500;
static const uint32_t BRIGHTNESS_CONFIRM_MS = 900;
// Brightness confirmation: 3-segment amber gauge in the bar
// zone (y=104, just above the fixed bar) + name only below
// (baseline y=123), no PWM number, covering neither the
// header nor the text block (max bottom y=94).
static const int16_t GAUGE_Y = 104;
static const int16_t GAUGE_H = 5;
static const int16_t GAUGE_SEGMENT_WIDTH = 16;
static const int16_t GAUGE_SEGMENT_GAP = 4;  // 3x16 + 2x4 = 56
static const int16_t CONFIRM_BASE_Y = 123;

// Bluetooth: state shared by rendering / state machine / BLE.
// pairingWindowUntil and rejectPairing are read/written from
// the BLE task: volatile, atomic 32-bit accesses.
static bool bleActive = false;
static bool bleConnected = false;
static bool bleAuthenticated = false;
static uint16_t bleHandle = 0;
static volatile uint32_t pairingWindowUntil = 0;
static volatile bool rejectPairing = false;
static uint8_t bleOverlay = 0;  // 1 window, 2 code, 3 erased
static uint32_t bleOverlayUntil = 0;
static uint32_t blePairingCode = 0;
static char bleLabelText[12] = "";
static uint32_t bleLabelUntil = 0;
static char lastBleCommand[65] = "";
static bool brightnessDirty = false;
static uint32_t brightnessDirtySince = 0;
static uint32_t bleConnectedSince = 0;
static volatile uint16_t bleKnownHandle = 0;
static volatile uint32_t bleQueueDrops = 0;
static uint32_t lastBleCommandMs = 0;
// Physical K1+K4 combo (pairing 2 s, erase 5 s).
static bool comboActive = false;
static uint32_t comboSince = 0;
static bool comboWindowOpened = false;
static bool comboErased = false;

// Custom broadcast received from the phone (text and/or
// smiley only): same states, same durations as catalog messages.
static bool customActive = false;
static bool customUrgent = false;
static bool customHasText = false;
static bool customHasSmiley = false;
static int customSmiley = 9;
static bool customSmiley3D = false;
static uint8_t customLevel = 0;
static char customText[40] = "";
static char customLines[3][16] = {"", "", ""};
static uint8_t customTier = 3;
static bool customCondensed = false;

// ============================================================
// 2. MESSAGES - the 44 confirmed by Georges, v4 ring
//
//    PRODUCT CONTENT, DO NOT TRANSLATE: the phrase strings and
//    the TFT line strings below are Georges' final selection,
//    kept EXACTLY as chosen (accents in the app phrase, ASCII
//    uppercase on the TFT). They are data, not code. Indexes
//    M0-M43 are stable forever: append at the end, never
//    reorder, or app favorites point at the wrong message.
//
//    phrase    = natural phrase, unchanged since v3
//    line1-3   = frozen TFT rendering (ASCII uppercase, breaks
//                computed offline, 148 px zone / 88 px block)
//    tier      = index into FONTS (0=22 pt ... 3=12 pt)
//    condensed = 90% variant of the tier (15 or 12 pt), picked
//                by the generator only when the normal width
//                of the same tier does not fit
//    block     = navigation block
//    level     = 0 normal (white, 4 px bar),
//                1 reminder (yellow, 6 px bar),
//                2 alert (yellow, corner brackets, no bar)
//    smiley    = frozen number, 2D preferred (majority style,
//                sharp outlines from afar; default already
//                validated in v3), 3D only when no 2D exists
//    2D numbers: 0 WOW, 1 SHOCK, 2 LOL, 3 OOPS, 4 POKER,
//                5 BOSS, 6 THUMB, 7 WAVE, 8 COLD, 9 ALERT
//    3D numbers: 0 WOW, 1 SHOCK, 2 LOL, 3 CHILL, 4 HEART,
//                5 BOSS, 6 DIZZY, 7 GO, 8 PARTY, 9 ALERT
//    Table generated offline from the v3 backup: do not edit
//    by hand between the markers; re-run the generator.
// ============================================================

struct Message {
  const char *phrase;
  const char *line1;
  const char *line2;
  const char *line3;
  uint8_t tier;
  bool condensed;
  Block block;
  uint8_t level;
  int8_t smiley;
  bool smiley3D;
};

// ---- BEGIN GENERATED TABLE (generer_v4.py) ----
static const Message MESSAGES[] = {
  // Block: Politeness
  {"gros merci", "GROS", "MERCI", "", 0, false, Block::Politeness, 0, 6, false},  // 0 largest tier (22 pt), util. 92%
  {"bonne route", "BONNE", "ROUTE", "", 1, false, Block::Politeness, 0, 7, false},  // 1 largest tier (18 pt), util. 86%
  {"je te laisse passer", "JE TE", "LAISSE", "PASSER", 1, false, Block::Politeness, 0, 7, false},  // 2 largest tier (18 pt), util. 98%
  {"belle auto", "BELLE", "AUTO", "", 0, false, Block::Politeness, 0, 5, false},  // 3 largest tier (22 pt), util. 95%
  {"beau son", "BEAU", "SON", "", 0, false, Block::Politeness, 0, 5, false},  // 4 largest tier (22 pt), util. 80%
  {"c'est chill", "C'EST", "CHILL", "", 0, false, Block::Politeness, 0, 6, false},  // 5 largest tier (22 pt), util. 86%
  {"respect !", "RESPECT!", "", "", 2, false, Block::Politeness, 0, 5, false},  // 6 largest tier (15 pt), util. 99%
  // Block: Apologies
  {"my bad", "MY BAD", "", "", 1, false, Block::Apologies, 0, 3, false},  // 7 util. 61% < 68 % in 22 pt/2L, stepped down to 18 pt/1L util. 93%
  {"oups désolé", "OUPS", "DESOLE", "", 1, false, Block::Apologies, 0, 3, false},  // 8 largest tier (18 pt), util. 98%
  {"c'est ma faute", "C'EST", "MA", "FAUTE", 1, false, Block::Apologies, 0, 3, false},  // 9 largest tier (18 pt), util. 79%
  {"sorry man", "SORRY", "MAN", "", 1, false, Block::Apologies, 0, 3, false},  // 10 largest tier (18 pt), util. 85%
  // Block: Humor
  {"let's gooo", "LET'S", "GOOO", "", 0, false, Block::Humor, 0, 0, false},  // 11 largest tier (22 pt), util. 89%
  {"enfin !", "ENFIN!", "", "", 0, false, Block::Humor, 0, 0, false},  // 12 largest tier (22 pt), util. 94%
  {"skill issue", "SKILL", "ISSUE", "", 0, false, Block::Humor, 0, 2, false},  // 13 largest tier (22 pt), util. 86%
  {"t'es un boss", "T'ES UN", "BOSS", "", 1, false, Block::Humor, 0, 5, false},  // 14 largest tier (18 pt), util. 94%
  {"bravo champion", "BRAVO", "CHAMPION", "", 2, true, Block::Humor, 0, 0, false},  // 15 largest tier (15 pt condensed), util. 98% ; condensed 90 % required (161 px in normal 15 pt, zone 148 px)
  {"tabarnak", "TABARNAK", "", "", 3, false, Block::Humor, 0, 1, false},  // 16 largest tier (12 pt), util. 91%
  {"chilling", "CHILLING", "", "", 2, false, Block::Humor, 0, 3, true},  // 17 largest tier (15 pt), util. 93%
  {"I am cruising", "I AM", "CRUISING", "", 2, false, Block::Humor, 0, 3, true},  // 18 largest tier (15 pt), util. 97%
  // Block: Patience
  {"pas pressé", "PAS", "PRESSE", "", 1, false, Block::Patience, 0, 3, true},  // 19 largest tier (18 pt), util. 97%
  {"ça avance pas", "CA", "AVANCE", "PAS", 2, false, Block::Patience, 0, 4, false},  // 20 largest tier (15 pt), util. 85%
  {"ce sera pas long", "CE SERA", "PAS", "LONG", 2, false, Block::Patience, 0, 7, false},  // 21 largest tier (15 pt), util. 89%
  {"j'attends moi aussi", "J'ATTENDS", "MOI AUSSI", "", 2, true, Block::Patience, 0, 4, false},  // 22 largest tier (15 pt condensed), util. 99% ; condensed 90 % required (164 px in normal 15 pt, zone 148 px)
  {"auto devant moi", "AUTO", "DEVANT", "MOI", 1, false, Block::Patience, 0, 4, false},  // 23 largest tier (18 pt), util. 99%
  {"on lâche pas", "ON", "LACHE", "PAS", 1, false, Block::Patience, 0, 7, true},  // 24 largest tier (18 pt), util. 82%
  {"Maudit pont", "MAUDIT", "PONT", "", 1, false, Block::Patience, 0, 2, false},  // 25 largest tier (18 pt), util. 93%
  {"on est-tu rendus ?", "ON", "EST-TU", "RENDUS?", 2, false, Block::Patience, 0, 4, false},  // 26 largest tier (15 pt), util. 97%
  {"patience mon grand", "PATIENCE", "MON", "GRAND", 2, true, Block::Patience, 0, 4, false},  // 27 largest tier (15 pt condensed), util. 91% ; condensed 90 % required (149 px in normal 15 pt, zone 148 px)
  // Block: Winter
  {"ça glisse en maudit", "CA GLISSE", "EN MAUDIT", "", 2, true, Block::Winter, 0, 8, false},  // 28 largest tier (15 pt condensed), util. 100% ; condensed 90 % required (165 px in normal 15 pt, zone 148 px)
  {"nids de poule", "NIDS DE", "POULE", "", 1, false, Block::Winter, 0, 8, false},  // 29 largest tier (18 pt), util. 97%
  {"attache ta tuque", "ATTACHE", "TA", "TUQUE", 2, false, Block::Winter, 0, 8, false},  // 30 largest tier (15 pt), util. 96%
  // Block: Urgent
  {"attention ! ralentis !", "ATTENTION!", "RALENTIS!", "", 3, false, Block::Urgent, 2, 9, false},  // 31 largest tier (12 pt), util. 97%
  {"TU AS UN FLAT !", "TU AS", "UN", "FLAT!", 1, false, Block::Urgent, 2, 1, false},  // 32 largest tier (18 pt), util. 72%
  {"police devant !", "POLICE", "DEVANT!", "", 2, false, Block::Urgent, 2, 9, false},  // 33 largest tier (15 pt), util. 87%
  {"allume tes lumières !", "ALLUME", "TES", "LUMIERES!", 2, true, Block::Urgent, 1, 9, false},  // 34 largest tier (15 pt condensed), util. 97% ; condensed 90 % required (160 px in normal 15 pt, zone 148 px)
  {"piéton devant", "PIETON", "DEVANT", "", 1, false, Block::Urgent, 2, 9, false},  // 35 largest tier (18 pt), util. 99%
  {"cycliste devant", "CYCLISTE", "DEVANT", "", 2, false, Block::Urgent, 2, 9, false},  // 36 largest tier (15 pt), util. 99%
  {"doucement", "DOUCEMENT", "", "", 3, true, Block::Urgent, 2, 8, false},  // 37 largest tier (12 pt condensed), util. 93% ; condensed 90 % required (151 px in normal 12 pt, zone 148 px)
  {"ton clignotant !", "TON", "CLIGNOTANT!", "", 3, true, Block::Urgent, 1, 9, false},  // 38 largest tier (12 pt condensed), util. 100% ; condensed 90 % required (163 px in normal 12 pt, zone 148 px)
  {"lâche ton cell !", "LACHE", "TON", "CELL!", 1, false, Block::Urgent, 1, 9, false},  // 39 largest tier (18 pt), util. 82%
  {"véhicule sur la droite !", "VEHICULE", "A DROITE!", "", 2, true, Block::Urgent, 2, 9, false},  // 40 largest tier (15 pt condensed), util. 92% ; condensed 90 % required (151 px in normal 15 pt, zone 148 px)
  {"radar devant", "RADAR", "DEVANT", "", 1, false, Block::Urgent, 2, 9, false},  // 41 largest tier (18 pt), util. 99%
  {"accident devant", "ACCIDENT", "DEVANT", "", 2, true, Block::Urgent, 2, 1, false},  // 42 largest tier (15 pt condensed), util. 95% ; condensed 90 % required (155 px in normal 15 pt, zone 148 px)
  {"regarde la route", "REGARDE", "LA", "ROUTE", 2, false, Block::Urgent, 1, 9, false},  // 43 largest tier (15 pt), util. 100%
};
static const int MESSAGE_COUNT = sizeof(MESSAGES) / sizeof(MESSAGES[0]);
// ---- END GENERATED TABLE ----

// Navigation blocks: header name, first message in the
// clockwise ring, message count. Every block is walked in
// the same direction: K2 climbs 1/N -> N/N. Urgent starts
// with ATTENTION! RALENTIS! (1/13) and ends with
// REGARDE LA ROUTE (13/13), right before home.
struct BlockInfo {
  const char *name;
  int ringFirst;
  int number;
};
static const BlockInfo BLOCK_INFOS[6] = {
  {"POLITESSE", 0, 7},
  {"EXCUSES", 7, 4},
  {"HUMOUR", 11, 8},
  {"PATIENCE", 19, 9},
  {"HIVER", 28, 3},
  {"URGENT", 31, 13},
};
// K3 jump order (next / previous block).
static const Block BLOCK_ORDER[6] = {
  Block::Politeness, Block::Apologies, Block::Humor,
  Block::Patience, Block::Winter, Block::Urgent,
};

static const BlockInfo &blockInfo(Block block) {
  return BLOCK_INFOS[(int)block];
}

// First message of a block (K3 entry the first time, before
// position memory; for Urgent, ATTENTION! RALENTIS!).
static int firstOfBlock(Block block) {
  return blockInfo(block).ringFirst;
}

// Position 1..N inside the block, in the K2 direction
// (preview header "PATIENCE 3/9", "URGENT 1/13").
static int positionInBlock(int index) {
  const Message &m = MESSAGES[index];
  return index - blockInfo(m.block).ringFirst + 1;
}

static int blockOrderIndex(Block block) {
  for (int i = 0; i < 6; i++) {
    if (BLOCK_ORDER[i] == block) return i;
  }
  return 0;
}

// ============================================================
// 3. BUTTONS - 30 ms debounce on all 4, never blocking
//    A press is accepted only once the signal has been stable
//    for 30 ms. readButtons returns two masks (bit 0 = K1,
//    bit 1 = K2, bit 2 = K3, bit 3 = K4): presses and
//    releases detected just now, exactly once each.
// ============================================================

struct Button {
  uint8_t pin;
  bool stableState;             // true = released (HIGH)
  bool rawState;               // last raw reading
  uint32_t lastChange;  // when the raw reading changed
  uint32_t pressedSince;        // accepted press (after debounce)
  bool longFired;          // long press already handled
  bool ignored;                 // loser of a simultaneous press,
                               // ignored until release
};

static Button buttons[4] = {
  {BTN_K1, true, true, 0, 0, false, false},
  {BTN_K2, true, true, 0, 0, false, false},
  {BTN_K3, true, true, 0, 0, false, false},
  {BTN_K4, true, true, 0, 0, false, false},
};

static void readButtons(uint32_t now, uint8_t &presses,
                        uint8_t &releases) {
  presses = 0;
  releases = 0;
  for (int i = 0; i < 4; i++) {
    Button &b = buttons[i];
    bool raw = digitalRead(b.pin) != LOW;  // true = released
    if (raw != b.rawState) {
      b.rawState = raw;
      b.lastChange = now;
    }
    if (raw != b.stableState &&
        now - b.lastChange >= DEBOUNCE_MS) {
      b.stableState = raw;
      if (!raw) {
        b.pressedSince = now;
        b.longFired = false;
        presses |= (uint8_t)(1 << i);
      } else {
        releases |= (uint8_t)(1 << i);
      }
    }
  }
}

static bool noButtonPressed() {
  for (int i = 0; i < 4; i++) {
    if (!buttons[i].stableState) return false;
  }
  return true;
}

// ============================================================
// 4. DISPLAY - double buffer
//    Every frame is drawn in full into a frame buffer
//    (GFXcanvas16, 160x128 = 40,960 bytes), then sent to the
//    display in one go: no flicker.
//    If allocation fails, honest fallback to direct drawing
//    (functional, smiley fades have no effect), reported on
//    the serial port.
// ============================================================

static Adafruit_ST7735 display(TFT_CS, TFT_DC, TFT_RST);
static GFXcanvas16 *frameBuffer = nullptr;  // nullptr = direct drawing

static Adafruit_GFX &target() {
  if (frameBuffer != nullptr) return *frameBuffer;
  return display;
}

static void present() {
  if (frameBuffer != nullptr) {
    display.drawRGBBitmap(0, 0, frameBuffer->getBuffer(), SCREEN_W, SCREEN_H);
  }
}

// Dims the image in the frame buffer (0 = black, 255 = intact).
static void dimFrameBuffer(uint8_t factor) {
  if (frameBuffer == nullptr || factor == 255) return;
  uint16_t *pixels = frameBuffer->getBuffer();
  const int count = SCREEN_W * SCREEN_H;
  for (int i = 0; i < count; i++) {
    uint16_t c = pixels[i];
    uint16_t r = (uint16_t)(((c >> 11) & 0x1F) * factor / 255);
    uint16_t v = (uint16_t)(((c >> 5) & 0x3F) * factor / 255);
    uint16_t b = (uint16_t)((c & 0x1F) * factor / 255);
    pixels[i] = (uint16_t)((r << 11) | (v << 5) | b);
  }
}

// Same idea for a single color (text fades, dimmed home).
//
static uint16_t dimColor(uint16_t c, uint8_t factor) {
  uint16_t r = (uint16_t)(((c >> 11) & 0x1F) * factor / 255);
  uint16_t v = (uint16_t)(((c >> 5) & 0x3F) * factor / 255);
  uint16_t b = (uint16_t)((c & 0x1F) * factor / 255);
  return (uint16_t)((r << 11) | (v << 5) | b);
}

// ============================================================
// 5. RENDERING - fixed grid, nothing moves
// ============================================================

static uint16_t textColorForLevel(uint8_t level) {
  return level == 0 ? COLOR_TEXT_NORMAL
                     : COLOR_TEXT_ATTENTION;
}

static const GFXfont *messageFont(uint8_t tier, bool condensed) {
  if (condensed && tier == 2) return &Nelo15Condensed;
  if (condensed) return &Nelo12Condensed;
  return FONTS[tier];
}

// Draws 1 to 3 lines centered on the ink, block centered on
// centerY, fixed baselines (no jump depending on
// punctuation). factor = fade (255 = full brightness).
static void drawLines(const char *line1, const char *line2,
                           const char *line3, uint8_t tier,
                           bool condensed, int16_t centerY,
                           uint16_t color, uint8_t factor) {
  Adafruit_GFX &g = target();
  const char *lines[3] = {line1, line2, line3};
  const int lineCount = line3[0] ? 3 : (line2[0] ? 2 : 1);
  const int16_t block = (int16_t)(CAP_HEIGHTS[tier] +
      (lineCount - 1) * LINE_SPACINGS[tier]);
  const int16_t top = (int16_t)(centerY - block / 2);
  g.setTextSize(1, 1);
  g.setTextWrap(false);
  g.setFont(messageFont(tier, condensed));
  g.setTextColor(dimColor(color, factor));
  for (int i = 0; i < lineCount; i++) {
    int16_t x1, y1;
    uint16_t w, h;
    g.getTextBounds(lines[i], 0, 0, &x1, &y1, &w, &h);
    // Ink-centered inside the fixed zone x 6..153; the FreeFont
    // cursor points at the baseline. Always setCursor after
    // setFont (upstream offset otherwise).
    int16_t cursorX = (int16_t)(TEXT_ZONE_X +
        (TEXT_ZONE_WIDTH - (int16_t)w) / 2 - x1);
    int16_t baseY = (int16_t)(top + CAP_HEIGHTS[tier] +
                              i * LINE_SPACINGS[tier]);
    g.setCursor(cursorX, baseY);
    g.print(lines[i]);
  }
  g.setFont(nullptr);
}

// Small centered UI text (header, help, confirmation).
static void drawUiText(const char *text, const GFXfont *font,
                            int16_t baseY, uint16_t color,
                            uint8_t factor) {
  Adafruit_GFX &g = target();
  g.setTextSize(1, 1);
  g.setTextWrap(false);
  g.setFont(font);
  int16_t x1, y1;
  uint16_t w, h;
  g.getTextBounds(text, 0, 0, &x1, &y1, &w, &h);
  g.setTextColor(dimColor(color, factor));
  g.setCursor((int16_t)((SCREEN_W - (int16_t)w) / 2 - x1), baseY);
  g.print(text);
  g.setFont(nullptr);
}

// Fixed accent per level: bar always at y=106 for levels
// 0-1, 4 corner brackets at level 2. Never absent, never
// moved, never blinking.
static void drawAccent(uint8_t level, uint8_t factor) {
  Adafruit_GFX &g = target();
  const uint16_t accent = dimColor(COLOR_ACCENT, factor);
  if (level < 2) {
    g.fillRect(BAR_X, BAR_Y, BAR_WIDTH,
               level == 1 ? BAR_H_LEVEL_1 : BAR_H_LEVEL_0,
               accent);
    return;
  }
  const int16_t i = CORNER_INSET;
  const int16_t e = CORNER_THICKNESS;
  const int16_t arm = CORNER_ARM;
  const int16_t xD = (int16_t)(SCREEN_W - i - arm);
  const int16_t xV = (int16_t)(SCREEN_W - i - e);
  const int16_t yB = (int16_t)(SCREEN_H - i - e);
  const int16_t yV = (int16_t)(SCREEN_H - i - arm);
  g.fillRect(i, i, arm, e, accent);    // top-left, horizontal
  g.fillRect(i, i, e, arm, accent);    // top-left, vertical
  g.fillRect(xD, i, arm, e, accent);   // top-right, horizontal
  g.fillRect(xV, i, e, arm, accent);   // top-right, vertical
  g.fillRect(i, yB, arm, e, accent);   // bottom-left, horizontal
  g.fillRect(i, yV, e, arm, accent);   // bottom-left, vertical
  g.fillRect(xD, yB, arm, e, accent);  // bottom-right, horizontal
  g.fillRect(xV, yV, e, arm, accent);  // bottom-right, vertical
}

// Brightness confirmation: brief, non-blocking, in the bar
// zone only - 3-segment amber gauge (JOUR 3 filled,
// CREPUSCULE 2, NUIT 1) + name only below, no PWM number,
// covering neither the preview header nor the text block.
static uint32_t confirmUntil = 0;
static char confirmText[16] = "";  // name only, never a PWM value
static int confirmIndex = 0;       // 0 day, 1 dusk, 2 night

static void drawBrightnessConfirm(uint32_t now) {
  if (now >= confirmUntil) return;
  Adafruit_GFX &g = target();
  // Local black background: the gauge replaces the bar during
  // the confirmation, the name stays readable over a smiley.
  g.fillRect(34, 101, 92, 27, COLOR_BACKGROUND);
  const int filled = 3 - confirmIndex;
  for (int i = 0; i < 3; i++) {
    const int16_t x = (int16_t)(BAR_X +
        i * (GAUGE_SEGMENT_WIDTH + GAUGE_SEGMENT_GAP));
    if (i < filled) {
      g.fillRect(x, GAUGE_Y, GAUGE_SEGMENT_WIDTH, GAUGE_H,
                 COLOR_ACCENT);
    } else {
      g.drawRect(x, GAUGE_Y, GAUGE_SEGMENT_WIDTH, GAUGE_H,
                 COLOR_ACCENT);
    }
  }
  drawUiText(confirmText, &NeloUi8,
                  CONFIRM_BASE_Y, COLOR_ACCENT, 255);
}

// Home screen: BONJOUR in 15 pt condensed centered on y=52
// (same optical center as broadcasts, 13 px margins), fixed
// bar at y=106. Two-line button help only, and only right
// after startup (withHelp); then a clean home: BONJOUR +
// bar. factor < 255 = dimmed, never any help while dimmed.
//
static void drawHome(uint8_t factor, bool withHelp) {
  Adafruit_GFX &g = target();
  g.fillScreen(COLOR_BACKGROUND);
  drawLines("BONJOUR", "", "", HOME_TIER, true,
                 BLOCK_CENTER_Y, COLOR_TEXT_NORMAL, factor);
  drawAccent(0, factor);
  if (!withHelp) return;
  drawUiText("K1/K2 MSG MAINTIEN", &NeloUi7Condensed,
                  HOME_HELP_BASE_Y, COLOR_ACCENT, factor);
  drawUiText("K3 LONG K4 LUMIERE", &NeloUi7Condensed,
                  (int16_t)(HOME_HELP_BASE_Y +
                            HOME_HELP_LINE_SPACING),
                  COLOR_ACCENT, factor);
}

// Navigation preview: single template - amber header
// "BLOCK n/N", message one tier below its broadcast size
// (12 pt floor), fixed accent for the level.
static void drawPreview(int index) {
  Adafruit_GFX &g = target();
  const Message &m = MESSAGES[index];
  g.fillScreen(COLOR_BACKGROUND);
  char header[24];
  snprintf(header, sizeof(header), "%s %d/%d", blockInfo(m.block).name,
           positionInBlock(index), blockInfo(m.block).number);
  drawUiText(header, &NeloUi8, PREVIEW_HEADER_BASE_Y,
                  COLOR_ACCENT, 255);
  const uint8_t previewTier =
      m.tier < 3 ? (uint8_t)(m.tier + 1) : 3;
  // With no tier step-down (12 pt), same center as the
  // broadcast: no jump when it starts. Preview condensed is
  // only for 12 pt bottlenecks; a 15 pt condensed message fits
  // in normal 12 pt in preview (same line breaks, narrower).
  const int16_t centerY = m.tier < 3
      ? PREVIEW_CENTER_Y : PREVIEW_CENTER_NO_STEP_DOWN_Y;
  const bool previewCondensed = m.condensed && m.tier == 3;
  drawLines(m.line1, m.line2, m.line3, previewTier,
                 previewCondensed, centerY,
                 textColorForLevel(m.level), 255);
  drawAccent(m.level, 255);
}

// Broadcast text screen, full v4 grid.
static void drawBroadcastText(int index, uint8_t factor) {
  Adafruit_GFX &g = target();
  const Message &m = MESSAGES[index];
  g.fillScreen(COLOR_BACKGROUND);
  drawLines(m.line1, m.line2, m.line3, m.tier,
                 m.condensed, BLOCK_CENTER_Y,
                 textColorForLevel(m.level), factor);
  drawAccent(m.level, factor);
}

// ============================================================
// 6. STATE MACHINE - home / preview / broadcast / rest
// ============================================================

static State state = State::Home;
static int selectedIndex = -1;   // -1 = home (anchor)
static int lastBroadcast = -1;   // for short K4 at home
static uint32_t stateSince = 0;   // start of the state / step
static int broadcastStep = 0;    // 0..3 depending on the sequence
static bool stableImageDrawn = false;
static bool frameForced = true;   // draw without waiting 20 ms
static bool homeDimmed = false;
static uint32_t homeSince = 0;
static uint32_t previewLastGesture = 0;
static uint32_t homeHelpUntil = 0;  // help for 10 s after startup
static uint32_t lastPressMs = 0;     // full home 60 s
// Per-block position memory for K3: last message seen in
// each block (initialized to the first of each block).
static int rememberedPositions[6] = {0, 7, 11, 19, 28, 31};
static SmileyState smileyState;

// Brightness (non-blocking ramp).
static int brightnessIndex = 0;
static uint8_t brightnessTarget = 255;
static uint8_t brightnessCurrent = 255;
static uint8_t brightnessStart = 255;
static uint32_t brightnessRampStart = 0;

// K1/K2 hold-to-scroll and pending long presses.
static int scrollButton = -1;  // 0 = K1, 1 = K2, -1 = none
static uint32_t nextScrollStep = 0;
static int scrollRepeats = 0;
static bool k3Pending = false;
static bool k4Pending = false;
// Context captured at the K3/K4 press: the broadcast may end
// during the hold, the action must stay the one intended at
// the press (jump from the origin block, K4 cancel with no
// re-broadcast, K4 long threshold frozen at the press).
static int k3OriginIndex = -1;
static uint32_t k4LongThresholdMs = LONG_PRESS_MS;
static bool k4FromBroadcast = false;

static bool isUrgentBroadcast(int index) {
  if (index == -2) return customUrgent;  // phone broadcast
  if (index < 0) return false;
  return MESSAGES[index].block == Block::Urgent;
}

// Wakes the backlight when leaving rest.
static void wakeIfResting() {
  if (state == State::Rest) analogWrite(TFT_BLK, brightnessCurrent);
}

static void showHome(uint32_t now, bool dimmed) {
  wakeIfResting();
  customActive = false;
  state = State::Home;
  selectedIndex = -1;
  homeDimmed = dimmed;
  homeSince = now;
  stateSince = now;
  stableImageDrawn = false;
  frameForced = true;
  Serial.println(dimmed ? "Home (dimmed)" : "Home BONJOUR");
}

static void enterPreview(int index, uint32_t now) {
  wakeIfResting();
  customActive = false;
  state = State::Preview;
  selectedIndex = index;
  rememberedPositions[(int)MESSAGES[index].block] = index;
  stateSince = now;
  previewLastGesture = now;
  stableImageDrawn = false;
  frameForced = true;
  Serial.print("Preview ");
  Serial.print(blockInfo(MESSAGES[index].block).name);
  Serial.print(" ");
  Serial.print(positionInBlock(index));
  Serial.print("/");
  Serial.print(blockInfo(MESSAGES[index].block).number);
  Serial.print(" : ");
  Serial.println(MESSAGES[index].phrase);
}

static void startBroadcast(int index, uint32_t now) {
  wakeIfResting();
  customActive = false;
  selectedIndex = index;
  lastBroadcast = index;
  rememberedPositions[(int)MESSAGES[index].block] = index;
  broadcastStep = 0;
  state = isUrgentBroadcast(index) ? State::BroadcastText
                                 : State::BroadcastSmiley;
  stateSince = now;
  stableImageDrawn = false;
  frameForced = true;
  if (state == State::BroadcastSmiley) smileyReset(smileyState);
  Serial.print("Broadcast: ");
  Serial.println(MESSAGES[index].phrase);
}

static void finishBroadcast(uint32_t now) {
  showHome(now, true);
}

// Duration of the current broadcast step.
static uint32_t broadcastStepDuration() {
  if (customActive) {
    const bool night = brightnessTarget == 64;
    if (customUrgent) {
      return broadcastStep == 1 ? URGENT_SMILEY_MS
                                 : URGENT_TEXT_MS;
    }
    if (!customHasSmiley) return night ? 3000 : 4000;  // text only
    if (!customHasText) return night ? 1800 : 2500;   // smiley only
    if (broadcastStep == 0) return SOCIAL_SMILEY_1_MS;
    if (broadcastStep == 2) return SOCIAL_SMILEY_2_MS;
    return SOCIAL_TEXT_MS;
  }
  if (isUrgentBroadcast(selectedIndex)) {
    // text 3.0 s, smiley 0.9 s, text 3.0 s
    return broadcastStep == 1 ? URGENT_SMILEY_MS : URGENT_TEXT_MS;
  }
  // smiley 1.1 s, text 2.4 s, smiley 0.9 s, text 2.4 s
  if (broadcastStep == 0) return SOCIAL_SMILEY_1_MS;
  if (broadcastStep == 2) return SOCIAL_SMILEY_2_MS;
  return SOCIAL_TEXT_MS;
}

// Preview before automatic broadcast: urgent 350 ms,
// social 650 ms (cancellable in both cases).
static uint32_t previewDuration(int index) {
  return isUrgentBroadcast(index) ? PREVIEW_URGENT_MS
                                 : PREVIEW_SOCIAL_MS;
}

static void advanceBroadcast(uint32_t now) {
  if (state != State::BroadcastSmiley &&
      state != State::BroadcastText) return;
  if (now - stateSince < broadcastStepDuration()) return;
  const bool urgent = isUrgentBroadcast(selectedIndex);
  bool last = urgent ? broadcastStep == 2
                          : broadcastStep == 3;
  if (customActive && !customUrgent &&
      (!customHasText || !customHasSmiley)) {
    last = broadcastStep == 0;  // text only / smiley only
  }
  // Night mode: a single social cycle (smiley, text). Urgent
  // keeps text -> smiley -> text even at night: never end on
  // a smiley alone.
  if (broadcastStep == 1 && brightnessTarget == 64 && !urgent) {
    last = true;
  }
  if (last) {
    finishBroadcast(now);
    return;
  }
  broadcastStep++;
  const bool text = customActive && !customHasSmiley
      ? true
      : urgent ? (broadcastStep % 2 == 0)
                : (broadcastStep % 2 == 1);
  state = text ? State::BroadcastText : State::BroadcastSmiley;
  stateSince = now;
  stableImageDrawn = false;
  frameForced = true;
  if (!text) smileyReset(smileyState);
}

// Ring: positions -1 (home) and 0..43. K2 moves forward in
// table order, K1 moves back; home sits between
// REGARDE LA ROUTE (43, Urgent 13/13) and GROS MERCI (0).
static int nextPosition(int position, int direction) {
  if (direction > 0) {
    if (position < 0) return 0;
    return position == MESSAGE_COUNT - 1 ? -1 : position + 1;
  }
  if (position < 0) return MESSAGE_COUNT - 1;
  return position == 0 ? -1 : position - 1;
}

// One K1/K2 step from the current screen. Returns true if the
// step crosses a block boundary (scroll notch).
static bool moveSelection(int direction, uint32_t now) {
  const int base = (state == State::Home || state == State::Rest ||
                    selectedIndex < 0)
                       ? -1 : selectedIndex;
  const int position = nextPosition(base, direction);
  if (position < 0) {
    showHome(now, false);
    return true;
  }
  const bool crossedBoundary =
      base < 0 || MESSAGES[position].block != MESSAGES[base].block;
  enterPreview(position, now);
  return crossedBoundary;
}

// K3 block jump: next (short) or previous (long), at the
// remembered position of the target block (first message the
// first time). From home: next = Politeness, previous =
// Urgent (ATTENTION! the first time). The origin block is
// the one captured at the press, even if the broadcast ended
// during the hold.
static void jumpBlock(int direction, uint32_t now) {
  Block target;
  if (k3OriginIndex < 0) {
    target = direction > 0 ? Block::Politeness : Block::Urgent;
  } else {
    const int order = blockOrderIndex(MESSAGES[k3OriginIndex].block);
    target = BLOCK_ORDER[(order + direction + 6) % 6];
  }
  enterPreview(rememberedPositions[(int)target], now);
}

// Short K4 (on release, under the long threshold captured at
// the press): back home / cancel broadcast. From full home,
// re-broadcast the last message through the preview
// (cancellable), never directly - especially urgent ones.
// If the broadcast ended during the hold, the cancel gesture
// re-broadcasts nothing.
static void k4ShortAction(uint32_t now) {
  if (k4FromBroadcast) {
    showHome(now, false);
  } else if (state == State::Home && !homeDimmed) {
    if (lastBroadcast >= 0) {
      enterPreview(lastBroadcast, now);
    } else {
      stableImageDrawn = false;
      frameForced = true;
    }
  } else if (state == State::Home && homeDimmed) {
    showHome(now, false);
  } else {
    showHome(now, false);
  }
}

// Long K4 (threshold captured at the press: 500 ms, 700 ms
// during a broadcast): next brightness, without losing the
// current screen. At rest, K4 only wakes (see handlePress)
// and never reaches here.
// Absolute brightness (long K4 cycle, phone L0/L1/L2):
// existing ramp + confirmation, index stored in NVS so it
// survives reboot. confirm=false at rest from the phone:
// silent, the screen stays black.
static void setBrightness(int index, uint32_t now,
                              bool confirm) {
  if (index < 0 || index > 2) return;
  const bool change = index != brightnessIndex;
  brightnessIndex = index;
  brightnessStart = brightnessCurrent;
  brightnessTarget = BRIGHTNESS_LEVELS[brightnessIndex];
  brightnessRampStart = now;
  if (confirm) {
    snprintf(confirmText, sizeof(confirmText), "%s",
             BRIGHTNESS_NAMES[brightnessIndex]);
    confirmIndex = brightnessIndex;
    confirmUntil = now + BRIGHTNESS_CONFIRM_MS;
    if (state == State::Rest) showHome(now, true);
  }
  if (change) {
    // Deferred persistence: written by handleBle once the value
    // has been stable for 2 s, never burst-written to flash.
    brightnessDirty = true;
    brightnessDirtySince = now;
  }
  stableImageDrawn = false;
  frameForced = true;
  Serial.print("Brightness ");
  Serial.println(BRIGHTNESS_NAMES[brightnessIndex]);
}

static void brightnessAction(uint32_t now) {
  setBrightness((brightnessIndex + 1) % 3, now, true);
}

static void updateBrightnessRamp(uint32_t now) {
  if (brightnessCurrent == brightnessTarget) return;
  const uint32_t elapsed = now - brightnessRampStart;
  uint8_t value;
  if (elapsed >= BRIGHTNESS_RAMP_MS) {
    value = brightnessTarget;
  } else {
    const int delta = (int)brightnessTarget - (int)brightnessStart;
    value = (uint8_t)((int)brightnessStart +
                       delta * (int)elapsed /
                           (int)BRIGHTNESS_RAMP_MS);
  }
  if (value != brightnessCurrent) {
    brightnessCurrent = value;
    if (state != State::Rest) analogWrite(TFT_BLK, brightnessCurrent);
  }
}

// --- Button handling -----------------------------------
// Simultaneous-press priority: K4 > K3 > K2 > K1. Losers are
// ignored until release. A new press cancels another button's
// scrolling or pending long press (never a surprise action
// on release).

// Immediate K3/K4 press feedback: amber strip at the bottom
// of the screen, present from the accepted press, filling up
// to the applicable long threshold. Drawn every frame
// (50/second) over the current screen, non-blocking.
static bool pressFeedbackActive() {
  return (k3Pending && !buttons[2].stableState) ||
         (k4Pending && !buttons[3].stableState);
}

static void drawPressFeedback(uint32_t now) {
  if (!pressFeedbackActive()) return;
  const int button = k3Pending ? 2 : 3;
  const uint32_t threshold = button == 2 ? LONG_PRESS_MS : k4LongThresholdMs;
  uint32_t elapsed = now - buttons[button].pressedSince;
  if (elapsed > threshold) elapsed = threshold;
  Adafruit_GFX &g = target();
  g.drawRect(PROGRESS_X, PROGRESS_Y, PROGRESS_WIDTH,
             PROGRESS_H, COLOR_ACCENT);
  const int16_t inner = (int16_t)(PROGRESS_WIDTH - 2);
  const int16_t filledWidth = (int16_t)(inner * (int32_t)elapsed /
                                   (int32_t)threshold);
  if (filledWidth > 0) {
    g.fillRect((int16_t)(PROGRESS_X + 1),
               (int16_t)(PROGRESS_Y + 1), filledWidth,
               (int16_t)(PROGRESS_H - 2), COLOR_ACCENT);
  }
}

static void handlePress(int i, uint32_t now) {
  lastPressMs = now;
  // Phone broadcast in progress: K1/K2/K3 cancel to home,
  // never a surprise jump to M43/M0. K4 keeps its v4
  // behavior.
  if (customActive && i < 3 &&
      (state == State::BroadcastSmiley ||
       state == State::BroadcastText)) {
    showHome(now, false);
    buttons[i].ignored = true;
    return;
  }
  if (i != 2 && k3Pending) {
    k3Pending = false;
    buttons[2].ignored = true;
  }
  if (i != 3 && k4Pending) {
    k4Pending = false;
    buttons[3].ignored = true;
  }
  if (scrollButton >= 0 && scrollButton != i) {
    buttons[scrollButton].ignored = true;
    scrollButton = -1;
  }
  if (i == 0 || i == 1) {
    // Immediate step + preview right away (30 ms debounce,
    // forced draw: preview visible within <= 50 ms).
    moveSelection(i == 0 ? -1 : 1, now);
    scrollButton = i;
    scrollRepeats = 0;
    nextScrollStep = now + SCROLL_FIRST_MS;
  } else if (i == 2) {
    // Short on release, long at 500 ms. Origin block captured;
    // at rest, immediate wake to dimmed home to show the
    // feedback, action on release or at the threshold.
    //
    k3Pending = true;
    k3OriginIndex = (state == State::Home || state == State::Rest ||
                      selectedIndex < 0)
                         ? -1 : selectedIndex;
    if (state == State::Rest) showHome(now, true);
    previewLastGesture = now;
    frameForced = true;  // feedback without waiting 20 ms
  } else {
    if (state == State::Rest) {
      // K4 at rest: home only, no other action, even when held
      // (button ignored until release).
      showHome(now, false);
      buttons[3].ignored = true;
      return;
    }
    // Short on release, long at the captured threshold: 700 ms
    // during a broadcast, 500 ms otherwise.
    k4Pending = true;
    k4FromBroadcast = state == State::BroadcastSmiley ||
                        state == State::BroadcastText;
    k4LongThresholdMs = k4FromBroadcast ? LONG_PRESS_K4_BROADCAST_MS
                                      : LONG_PRESS_MS;
    previewLastGesture = now;
    frameForced = true;  // feedback without waiting 20 ms
  }
}

static void handleRelease(int i, uint32_t now) {
  if (i == 0 || i == 1) {
    if (scrollButton == i) scrollButton = -1;
    if (state == State::Preview) previewLastGesture = now;
    return;
  }
  const uint32_t duration = now - buttons[i].pressedSince;
  if (i == 2 && k3Pending) {
    k3Pending = false;
    if (duration >= LONG_PRESS_MS && !buttons[i].longFired) {
      buttons[i].longFired = true;
      jumpBlock(-1, now);
    } else if (!buttons[i].longFired) {
      jumpBlock(1, now);
    }
  }
  if (i == 3 && k4Pending) {
    k4Pending = false;
    if (duration >= k4LongThresholdMs && !buttons[i].longFired) {
      buttons[i].longFired = true;
      brightnessAction(now);
    } else if (!buttons[i].longFired) {
      k4ShortAction(now);
    }
  }
  // The preview delay runs from release, even after a long
  // press held over 650 ms (brightness, block jump).
  if (state == State::Preview) previewLastGesture = now;
}

static void handleButtons(uint32_t now) {
  uint8_t presses, releases;
  readButtons(now, presses, releases);

  // Physical K1+K4 combo: held together 2 s = 60 s BLE
  // pairing window, 5 s = erase bonds. Detected before the
  // K4>K3>K2>K1 priority, both buttons' individual actions
  // suppressed, screen brought back home to cancel any
  // preview started by the first press.
  const bool k1Held = !buttons[0].stableState;
  const bool k4Held = !buttons[3].stableState;
  const uint32_t comboGap = buttons[0].pressedSince >
          buttons[3].pressedSince
      ? buttons[0].pressedSince - buttons[3].pressedSince
      : buttons[3].pressedSince - buttons[0].pressedSince;
  if (!comboActive && k1Held && k4Held &&
      buttons[1].stableState && buttons[2].stableState &&
      comboGap <= 600) {
    comboActive = true;
    comboSince = now;
    comboWindowOpened = false;
    comboErased = false;
    k3Pending = false;
    k4Pending = false;
    scrollButton = -1;
    buttons[0].ignored = true;
    buttons[3].ignored = true;
    lastPressMs = now;
    showHome(now, false);
    bleOverlay = 4;  // immediate combo feedback
    bleOverlayUntil = now + 6000;
    presses = 0;
  }
  if (comboActive) {
    lastPressMs = now;
    if (!comboWindowOpened &&
        now - comboSince >= 2000) {
      comboWindowOpened = true;
      openPairingWindow(now);
    }
    if (!comboErased && now - comboSince >= 5000) {
      comboErased = true;
      eraseBleBonds(now);
    }
    if (!k1Held || !k4Held) {
      comboActive = false;
      if (bleOverlay == 4) bleOverlay = 0;
      // The window stays open 60 s, and so does the overlay.
    }
    for (int i = 0; i < 4; i++) {
      if (releases & (1 << i)) buttons[i].ignored = false;
    }
    return;
  }

  if (presses != 0) {
    int chosen = 0;
    for (int i = 3; i >= 0; i--) {  // K4 > K3 > K2 > K1
      if (presses & (1 << i)) { chosen = i; break; }
    }
    for (int i = 0; i < 4; i++) {
      if (i != chosen && (presses & (1 << i))) {
        buttons[i].ignored = true;
      }
    }
    handlePress(chosen, now);
  }

  for (int i = 0; i < 4; i++) {
    if (releases & (1 << i)) {
      if (!buttons[i].ignored) handleRelease(i, now);
      buttons[i].ignored = false;
    }
  }

  // K3/K4 long presses, fired during the hold.
  if (k3Pending && !buttons[2].stableState &&
      !buttons[2].longFired &&
      now - buttons[2].pressedSince >= LONG_PRESS_MS) {
    buttons[2].longFired = true;
    k3Pending = false;
    jumpBlock(-1, now);
  }
  if (k4Pending && !buttons[3].stableState &&
      !buttons[3].longFired &&
      now - buttons[3].pressedSince >= k4LongThresholdMs) {
    buttons[3].longFired = true;
    k4Pending = false;
    brightnessAction(now);
  }
}

// K1/K2 hold-to-scroll: first step immediate (in
// handlePress), repeat after 450 ms, 220 ms six times, then
// 180 ms (floor); +300 ms notch after an automatic step
// that
// crosses a block boundary (time to see the header).
static void handleScrolling(uint32_t now) {
  if (scrollButton < 0) return;
  if (buttons[scrollButton].stableState) {
    scrollButton = -1;
    return;
  }
  if (now < nextScrollStep) return;
  lastPressMs = now;  // holding = press in progress
  const bool crossedBoundary =
      moveSelection(scrollButton == 0 ? -1 : 1, now);
  scrollRepeats++;
  uint32_t interval = scrollRepeats <= SCROLL_SLOW_STEPS
                            ? SCROLL_SLOW_MS
                            : SCROLL_FAST_MS;
  if (crossedBoundary) interval += BLOCK_NOTCH_MS;
  nextScrollStep = now + interval;
}

// Deadlines: preview -> broadcast after 350 ms (urgent) or
// 650 ms (social) with no press; dimmed home -> rest after
// 5 s; full home -> rest after 60 s with no press.
static void handleDeadlines(uint32_t now) {
  if (state == State::Preview && noButtonPressed() &&
      now - previewLastGesture >= previewDuration(selectedIndex)) {
    startBroadcast(selectedIndex, now);
    return;
  }
  if (state == State::Home && homeDimmed &&
      now - homeSince >= HOME_DIMMED_MS) {
    state = State::Rest;
    stateSince = now;
    stableImageDrawn = false;
    frameForced = true;
    Serial.println("Rest: black screen");
    return;
  }
  if (state == State::Home && !homeDimmed &&
      noButtonPressed() &&
      now - lastPressMs >= HOME_FULL_MS) {
    state = State::Rest;
    stateSince = now;
    stableImageDrawn = false;
    frameForced = true;
    Serial.println("Rest: black screen (full home 60 s)");
  }
}

// Draws the current state's frame. Called at a fixed rate
// (50 frames/second) and immediately after every action.
static void drawFrame(uint32_t now) {
  // Brightness confirmation over: redraw without it.
  static bool confirmVisible = false;
  const bool confirmActive = now < confirmUntil;
  if (confirmVisible && !confirmActive) {
    stableImageDrawn = false;
  }
  confirmVisible = confirmActive;

  // Home help over (10 s after startup): redraw the clean
  // home.
  static bool helpVisible = false;
  const bool helpActive = state == State::Home && !homeDimmed &&
                          now < homeHelpUntil;
  if (helpVisible && !helpActive) stableImageDrawn = false;
  helpVisible = helpActive;

  // K3/K4 feedback: redraw every frame while the button is
  // held, then one last frame without the bar.
  const bool feedback = pressFeedbackActive();
  if (feedback) stableImageDrawn = false;

  // Priority pairing overlay, transient BLE label: same
  // redraw rules as the brightness confirmation.
  static bool labelVisible = false;
  const bool labelActive = now < bleLabelUntil;
  if (labelVisible && !labelActive) stableImageDrawn = false;
  labelVisible = labelActive;
  if (bleOverlay != 0 && now < bleOverlayUntil) {
    static int overlayDrawn = 0;
    static uint32_t codeDrawn = 0;
    static int progressDrawn = -1;
    const int progress = bleOverlay == 4
        ? (int)((now - comboSince) / 100) : -1;
    if (overlayDrawn != bleOverlay ||
        codeDrawn != blePairingCode ||
        progressDrawn != progress ||
        !stableImageDrawn) {
      drawBleOverlay(now);
      present();
      overlayDrawn = bleOverlay;
      codeDrawn = blePairingCode;
      progressDrawn = progress;
      stableImageDrawn = true;
    }
    return;
  }

  switch (state) {
    case State::Home: {
      if (stableImageDrawn) break;
      drawHome(homeDimmed ? HOME_DIMMED_FACTOR
                                     : 255,
                      helpActive);
      drawBrightnessConfirm(now);
      drawBleDot(homeDimmed ? HOME_DIMMED_FACTOR
                                      : 255);
      drawBleLabel(now);
      drawPressFeedback(now);
      present();
      stableImageDrawn = !feedback;
      break;
    }

    case State::Preview: {
      if (stableImageDrawn) break;
      drawPreview(selectedIndex);
      drawBrightnessConfirm(now);
      drawBleDot(255);
      drawPressFeedback(now);
      present();
      stableImageDrawn = !feedback;
      break;
    }

    case State::Rest: {
      if (stableImageDrawn) break;
      target().fillScreen(COLOR_BACKGROUND);
      present();
      analogWrite(TFT_BLK, 0);  // true black, no halo
      stableImageDrawn = true;
      break;
    }

    case State::BroadcastSmiley: {
      const int smileyIdx = customActive
          ? customSmiley : MESSAGES[selectedIndex].smiley;
      const bool smiley3D = customActive
          ? customSmiley3D : MESSAGES[selectedIndex].smiley3D;
      if (smiley3D) {
        drawSmiley3D(target(), smileyIdx, 0, 0, SCREEN_W, SCREEN_H,
                     smileyState, now);
      } else {
        drawSmiley2D(target(), smileyIdx, 0, 0, SCREEN_W, SCREEN_H,
                     smileyState, now);
      }
      // Fade in and out, 110/255 floor: the smiley never
      // disappears into a black dip.
      const uint32_t elapsed = now - stateSince;
      const uint32_t remaining = broadcastStepDuration() - elapsed;
      uint32_t fade = elapsed < remaining ? elapsed : remaining;
      if (fade < SMILEY_FADE_MS) {
        const float t = (float)fade / (float)SMILEY_FADE_MS;
        const uint8_t factor = (uint8_t)(
            SMILEY_FADE_FLOOR +
            (255 - SMILEY_FADE_FLOOR) * sqrtf(t));
        dimFrameBuffer(factor);
      }
      drawBrightnessConfirm(now);
      drawPressFeedback(now);
      present();
      break;
    }

    case State::BroadcastText: {
      const uint32_t elapsed = now - stateSince;
      if (elapsed < TEXT_ENTRY_MS) {
        // Fade-only entry, no vertical movement, starting at
        // 200/255: readable from the very first frame.
        const uint32_t t = elapsed * 255 / TEXT_ENTRY_MS;
        const uint32_t eased = 255 - (255 - t) * (255 - t) / 255;
        const uint8_t factor = (uint8_t)(
            TEXT_ENTRY_START +
            (255 - TEXT_ENTRY_START) * eased / 255);
        if (customActive) {
          target().fillScreen(COLOR_BACKGROUND);
          drawLines(customLines[0], customLines[1],
                         customLines[2], customTier,
                         customCondensed, BLOCK_CENTER_Y,
                         textColorForLevel(customLevel), factor);
          drawAccent(customLevel, factor);
        } else {
          drawBroadcastText(selectedIndex, factor);
        }
        drawBrightnessConfirm(now);
        drawPressFeedback(now);
        present();
        stableImageDrawn = false;
      } else if (!stableImageDrawn) {
        if (customActive) {
          target().fillScreen(COLOR_BACKGROUND);
          drawLines(customLines[0], customLines[1],
                         customLines[2], customTier,
                         customCondensed, BLOCK_CENTER_Y,
                         textColorForLevel(customLevel), 255);
          drawAccent(customLevel, 255);
        } else {
          drawBroadcastText(selectedIndex, 255);
        }
        drawBrightnessConfirm(now);
        drawPressFeedback(now);
        present();
        stableImageDrawn = !feedback;
      }
      break;
    }
  }
}

// ============================================================
// 7. BLUETOOTH LE - phone (protocol v1, see the BLE protocol
//    notes in firmware/README.md)
//
//    Principle: the phone has already chosen (favorite, voice),
//    immediate broadcast with no preview; the buttons browse,
//    preview kept. Last explicit intent wins, no message
//    queue. BLE callbacks run in the host task: they copy
//    bytes into a queue and return. Everything else happens
//    here, in loop().
// ============================================================

static NimBLEServer *bleServer = nullptr;
static NimBLECharacteristic *bleStateChr = nullptr;
static QueueHandle_t bleQueue = nullptr;

// Published snapshot, to notify changes coming from the
// buttons as well as the phone, without scattering BLE
// calls through the state machine.
static int snapshotState = -1;
static int snapshotIndex = -99;
static int snapshotBrightness = -1;
static int snapshotBle = -1;
static int snapshotStep = -1;

static void buildBleState(char *buf, size_t size) {
  const char *stateName = "ACCUEIL";
  if (state == State::Preview) stateName = "APERCU";
  else if (state == State::Rest) stateName = "REPOS";
  else if (state == State::BroadcastSmiley ||
           state == State::BroadcastText) stateName = "DIFFUSION";
  const char *step = state == State::BroadcastSmiley ? "SMILEY"
                      : state == State::BroadcastText ? "TEXTE" : "-";
  snprintf(buf, size,
           "v=1;cat=44;etat=%s;attenue=%d;msg=%d;etape=%s;"
           "lumin=%d;ble=%d;auth=%d;pertes=%lu;texte=%s;"
           "lignes=%s|%s|%s;palier=%d",
           stateName,
           state == State::Home && homeDimmed ? 1 : 0,
           selectedIndex, step,
           brightnessIndex, bleConnected ? 1 : 0,
           bleAuthenticated ? 1 : 0,
           (unsigned long)bleQueueDrops,
           customActive ? customText : "",
           customActive ? customLines[0] : "",
           customActive ? customLines[1] : "",
           customActive ? customLines[2] : "",
           customActive ? (int)customTier : -1);
}

// Updates the readable value of the State characteristic and,
// if shortReply != nullptr, sends a short notification
// (<= 20 bytes: fits even at MTU 23). The full detail is
// then read from the same characteristic (long read).
static void publishBleState(const char *shortReply) {
  if (bleStateChr == nullptr) return;
  char full[192];
  buildBleState(full, sizeof(full));
  if (shortReply != nullptr && bleConnected) {
    bleStateChr->notify((const uint8_t *)shortReply, strlen(shortReply),
                       bleHandle);
  }
  bleStateChr->setValue((const uint8_t *)full, strlen(full));
  snapshotState = (int)state;
  snapshotIndex = selectedIndex;
  snapshotBrightness = brightnessIndex;
  snapshotBle = bleConnected ? 1 : 0;
  snapshotStep = broadcastStep;
}

static void replyBle(const char *shortReply) {
  publishBleState(shortReply);
}

// Discreet connection dot, v4 grid: aligned with the bar
// (y=106), separated from it by the 6 px margin. Filled =
// connected, outline = advertising. Never during a
// broadcast (the driver behind reads only the message),
// never at rest, no blinking.
static void drawBleDot(uint8_t factor) {
  if (!bleActive) return;
  Adafruit_GFX &g = target();
  const uint16_t accent = dimColor(COLOR_ACCENT, factor);
  if (bleConnected && bleAuthenticated) {
    g.fillRect(114, BAR_Y, 4, 4, accent);
  } else {
    g.drawRect(114, BAR_Y, 4, 4, accent);
  }
}

// Transient BLE OK / BLE NON label, full home only, same
// line as the brightness name. Dropped if the brightness
// confirmation is active (no display queue).
//
static void drawBleLabel(uint32_t now) {
  if (now >= bleLabelUntil) return;
  if (now < confirmUntil) return;
  target().fillRect(BAR_X, 113, BAR_WIDTH, 12, COLOR_BACKGROUND);
  drawUiText(bleLabelText, &NeloUi8,
                  CONFIRM_BASE_Y, COLOR_ACCENT, 255);
}

static void showBleLabel(const char *text,
                              uint32_t now) {
  if (state != State::Home || homeDimmed) return;
  snprintf(bleLabelText, sizeof(bleLabelText), "%s", text);
  bleLabelUntil = now + 1200;
  stableImageDrawn = false;
  frameForced = true;
}

// Priority overlay: pairing (window open, code to enter,
// bonds erased). Same grid: amber title at the top, content
// centered on y=52, fixed bar at y=106. Broadcast timers
// keep running underneath; the overlay blocks nothing.
static void drawBleOverlay(uint32_t now) {
  if (bleOverlay == 0 || now >= bleOverlayUntil) return;
  Adafruit_GFX &g = target();
  g.fillScreen(COLOR_BACKGROUND);
  if (bleOverlay == 1) {
    drawUiText("APPARIAGE BLE", &NeloUi8,
                    PREVIEW_HEADER_BASE_Y, COLOR_ACCENT, 255);
    drawLines("CONNECTE", "TON IPHONE", "", 3, true,
                   BLOCK_CENTER_Y, COLOR_TEXT_NORMAL, 255);
  } else if (bleOverlay == 2) {
    char code[12];
    snprintf(code, sizeof(code), "%06lu",
             (unsigned long)blePairingCode);
    drawUiText("CODE BLE", &NeloUi8, PREVIEW_HEADER_BASE_Y,
                    COLOR_ACCENT, 255);
    drawLines(code, "", "", 1, false, BLOCK_CENTER_Y,
                   COLOR_TEXT_NORMAL, 255);
    drawUiText("SUR TON IPHONE",
                    &NeloUi7Condensed, HOME_HELP_BASE_Y,
                    COLOR_ACCENT, 255);
  } else if (bleOverlay == 4) {
    drawUiText("APPARIAGE BLE", &NeloUi8,
                    PREVIEW_HEADER_BASE_Y, COLOR_ACCENT, 255);
    drawLines("MAINTIENS", "K1 + K4", "", 3, true,
                   BLOCK_CENTER_Y, COLOR_TEXT_NORMAL, 255);
    const uint32_t elapsed = now - comboSince;
    const uint32_t clamped = elapsed > 5000 ? 5000 : elapsed;
    g.drawRect(PROGRESS_X, PROGRESS_Y, PROGRESS_WIDTH,
               PROGRESS_H, COLOR_ACCENT);
    const int16_t filledWidth = (int16_t)(
        (PROGRESS_WIDTH - 2) * (int32_t)clamped / 5000);
    if (filledWidth > 0) {
      g.fillRect((int16_t)(PROGRESS_X + 1),
                 (int16_t)(PROGRESS_Y + 1), filledWidth,
                 (int16_t)(PROGRESS_H - 2), COLOR_ACCENT);
    }
    drawUiText(comboWindowOpened
                        ? "RELACHE : FENETRE OUVERTE"
                        : "2S FENETRE  5S EFFACER",
                    &NeloUi7Condensed, HOME_HELP_BASE_Y,
                    COLOR_ACCENT, 255);
  } else {
    drawLines("BLE", "EFFACE", "", 2, false, BLOCK_CENTER_Y,
                   COLOR_TEXT_NORMAL, 255);
  }
  drawAccent(0, 255);
  drawBleDot(255);
}

// --- Custom text: normalization + composition ------
// v4 font: A-Z 0-9 ' ! ? - and space only. Everything else
// is folded (accents) or cleanly rejected, never shown as
// a wrong glyph, never silently truncated.

// Folds one Unicode code point to the panel ASCII set.
// Writes 0, 1 or 2 characters to out, returns the count,
// or -1 if the character cannot be normalized.
static int foldCodePoint(uint32_t cp, char *out) {
  if (cp >= 'a' && cp <= 'z') { out[0] = (char)(cp - 32); return 1; }
  if ((cp >= 'A' && cp <= 'Z') || (cp >= '0' && cp <= '9') ||
      cp == '\'' || cp == '!' || cp == '?' || cp == '-') {
    out[0] = (char)cp; return 1;
  }
  if (cp == ' ' || cp == 0x00A0 || cp == 0x202F || cp == 0x2009 ||
      cp == 0x2007 || cp == '/' || cp == '\\' ||
      cp == '|') { out[0] = ' '; return 1; }
  if (cp == 0x200D || cp == 0xFE0F || cp == 0x20E3) return 0;
  if (cp == 0x0102 || cp == 0x0103) { out[0] = 'A'; return 1; }
  if (cp == 0x0218 || cp == 0x0219) { out[0] = 'S'; return 1; }
  if (cp == 0x021A || cp == 0x021B) { out[0] = 'T'; return 1; }
  if (cp == '&') { out[0] = 'E'; out[1] = 'T'; return 2; }
  if (cp == 0x2019 || cp == 0x2018) { out[0] = '\''; return 1; }
  if (cp == 0x2013 || cp == 0x2014) { out[0] = '-'; return 1; }
  // Punctuation missing from the font: removed.
  if (cp == ',' || cp == '.' || cp == ';' || cp == ':' ||
      cp == '"' || cp == '(' || cp == ')' || cp == 0x00AB ||
      cp == 0x00BB || cp == 0x2026) return 0;
  // Latin accents, upper and lower case.
  if ((cp >= 0x00C0 && cp <= 0x00C5) ||
      (cp >= 0x00E0 && cp <= 0x00E5)) { out[0] = 'A'; return 1; }
  if (cp == 0x00C6 || cp == 0x00E6) {
    out[0] = 'A'; out[1] = 'E'; return 2;
  }
  if (cp == 0x00C7 || cp == 0x00E7) { out[0] = 'C'; return 1; }
  if ((cp >= 0x00C8 && cp <= 0x00CB) ||
      (cp >= 0x00E8 && cp <= 0x00EB)) { out[0] = 'E'; return 1; }
  if ((cp >= 0x00CC && cp <= 0x00CF) ||
      (cp >= 0x00EC && cp <= 0x00EF)) { out[0] = 'I'; return 1; }
  if (cp == 0x00D1 || cp == 0x00F1) { out[0] = 'N'; return 1; }
  if ((cp >= 0x00D2 && cp <= 0x00D6) ||
      (cp >= 0x00F2 && cp <= 0x00F6)) { out[0] = 'O'; return 1; }
  if ((cp >= 0x00D9 && cp <= 0x00DC) ||
      (cp >= 0x00F9 && cp <= 0x00FC)) { out[0] = 'U'; return 1; }
  if (cp == 0x00DD || cp == 0x00FD || cp == 0x00FF) {
    out[0] = 'Y'; return 1;
  }
  if (cp == 0x0152 || cp == 0x0153) {
    out[0] = 'O'; out[1] = 'E'; return 2;
  }
  if (cp == 0x00DF) { out[0] = 'S'; out[1] = 'S'; return 2; }
  return -1;
}

// Normalizes UTF-8 text to the panel ASCII set.
// Returns the length, or -1 (character), -2 (invalid UTF-8).
static int normalizeText(const uint8_t *in, size_t length,
                           char *out, size_t outSize) {
  size_t o = 0;
  size_t i = 0;
  while (i < length) {
    const uint8_t c = in[i];
    uint32_t cp;
    size_t n;
    if (c < 0x80) { cp = c; n = 1; }
    else if ((c & 0xE0) == 0xC0) { cp = c & 0x1F; n = 2; }
    else if ((c & 0xF0) == 0xE0) { cp = c & 0x0F; n = 3; }
    else if ((c & 0xF8) == 0xF0) { cp = c & 0x07; n = 4; }
    else return -2;
    if (i + n > length) return -2;
    for (size_t k = 1; k < n; k++) {
      if ((in[i + k] & 0xC0) != 0x80) return -2;
      cp = (cp << 6) | (in[i + k] & 0x3F);
    }
    // Overlong forms and surrogates: rejected.
    if ((n == 2 && cp < 0x80) || (n == 3 && cp < 0x800) ||
        (n == 4 && cp < 0x10000) || cp > 0x10FFFF ||
        (cp >= 0xD800 && cp <= 0xDFFF)) return -2;
    i += n;
    if (cp >= 0x0300 && cp <= 0x036F) continue;  // combining accent
    if (cp >= 0x1F300) continue;                 // emoji: removed
    char folded[2];
    const int r = foldCodePoint(cp, folded);
    if (r < 0) return -1;
    for (int k = 0; k < r; k++) {
      if (o + 1 >= outSize) { out[o] = '\0'; return -3; }
      out[o++] = folded[k];
    }
  }
  out[o] = '\0';
  // Spaces merged and trimmed, space before ! and ? removed
  // (RESPECT ! -> RESPECT!, as in the v4 table).
  char clean[64];
  size_t p = 0;
  bool pendingSpace = false;
  for (size_t k = 0; k < o; k++) {
    const char ch = out[k];
    if (ch == ' ') { pendingSpace = p > 0; continue; }
    if (pendingSpace && ch != '!' && ch != '?') {
      clean[p++] = ' ';
    }
    pendingSpace = false;
    clean[p++] = ch;
  }
  clean[p] = '\0';
  memcpy(out, clean, p + 1);
  return (int)p;
}

static int lineWidth(const char *line, uint8_t tier,
                        bool condensed) {
  Adafruit_GFX &g = target();
  g.setTextSize(1, 1);
  g.setTextWrap(false);
  g.setFont(messageFont(tier, condensed));
  int16_t x1, y1;
  uint16_t w, h;
  g.getTextBounds(line, 0, 0, &x1, &y1, &w, &h);
  g.setFont(nullptr);
  return (int)w;
}

// Composes the normalized text on the v4 tiers: largest tier
// that fits in 1 to 3 lines (22 pt: 2 lines max, 88 px
// block), breaks at spaces only, most balanced split. Fills
// customLines/customTier/customCondensed.
// Returns 0 ok, 1 word too long, 2 does not fit.
static int composeCustomText(const char *text) {
  char words[6][16];
  int wordCount = 0;
  const char *p = text;
  while (*p && wordCount < 6) {
    const char *start = p;
    while (*p && *p != ' ') p++;
    const size_t len = (size_t)(p - start);
    if (len >= sizeof(words[0])) return 1;
    memcpy(words[wordCount], start, len);
    words[wordCount][len] = '\0';
    wordCount++;
    if (*p == ' ') p++;
  }
  if (wordCount == 0) return 2;
  for (int i = 0; i < wordCount; i++) {
    if (lineWidth(words[i], 3, true) > TEXT_ZONE_WIDTH) {
      return 1;
    }
  }
  static const uint8_t TRY_TIERS[6] = {0, 1, 2, 2, 3, 3};
  static const bool TRY_CONDENSED[6] = {
    false, false, false, true, false, true,
  };
  for (int attempt = 0; attempt < 6; attempt++) {
    const uint8_t tier = TRY_TIERS[attempt];
    const bool condensed = TRY_CONDENSED[attempt];
    const int maxLines = tier == 0 ? 2 : 3;
    int bestScore = 100000;
    int bestLineCount = 0;
    char best[3][16] = {"", "", ""};
    // Every split into 1..maxLines lines.
    for (int l1 = 1; l1 <= wordCount; l1++) {
      for (int l2 = l1; l2 <= wordCount; l2++) {
        const int lineCount = l2 == wordCount ? (l1 == wordCount ? 1 : 2) : 3;
        if (lineCount > maxLines) continue;
        if (lineCount == 3 && l2 == l1) continue;
        char lines[3][16] = {"", "", ""};
        const int bounds[4] = {0, l1, l2, wordCount};
        bool fits = true;
        int maxWidth = 0;
        for (int li = 0; li < lineCount && fits; li++) {
          for (int mi = bounds[li]; mi < bounds[li + 1]; mi++) {
            const size_t current = strlen(lines[li]);
            const size_t added = strlen(words[mi]) +
                                 (mi > bounds[li] ? 1 : 0);
            if (current + added >= sizeof(lines[li])) {
              fits = false;
              break;
            }
            if (mi > bounds[li]) strcat(lines[li], " ");
            strcat(lines[li], words[mi]);
          }
          if (!fits) break;
          const int w = lineWidth(lines[li], tier, condensed);
          if (w > TEXT_ZONE_WIDTH) fits = false;
          if (w > maxWidth) maxWidth = w;
        }
        if (!fits) continue;
        const int score = maxWidth * 4 + lineCount;
        if (score < bestScore) {
          bestScore = score;
          bestLineCount = lineCount;
          memcpy(best, lines, sizeof(best));
        }
      }
    }
    if (bestLineCount > 0) {
      memcpy(customLines, best, sizeof(customLines));
      customTier = tier;
      customCondensed = condensed;
      return 0;
    }
  }
  return 2;
}

// Starts a custom broadcast (text and/or smiley).
// level 0 = social white, 2 = urgent yellow corner brackets.
static void startCustom(uint32_t now, bool urgent,
                          bool hasText, bool hasSmiley,
                          int smiley, bool smiley3D) {
  wakeIfResting();
  customActive = true;
  customUrgent = urgent;
  customHasText = hasText;
  customHasSmiley = hasSmiley;
  customSmiley = smiley;
  customSmiley3D = smiley3D;
  customLevel = urgent ? 2 : 0;
  selectedIndex = -2;
  lastBroadcast = -1;
  broadcastStep = 0;
  state = (urgent || !hasSmiley) ? State::BroadcastText
                                 : State::BroadcastSmiley;
  stateSince = now;
  stableImageDrawn = false;
  frameForced = true;
  if (state == State::BroadcastSmiley) smileyReset(smileyState);
  Serial.print("BLE broadcast: ");
  Serial.println(hasText ? customText : "smiley only");
}

// A button held during a destructive phone command is
// neutralized until release: never a surprise action when
// Georges releases K3 after sending.
static void neutralizeHeldButtons() {
  k3Pending = false;
  k4Pending = false;
  scrollButton = -1;
  for (int i = 0; i < 4; i++) {
    if (!buttons[i].stableState) buttons[i].ignored = true;
  }
}

static bool parseNumber(const char *s, int &value) {
  if (*s == '\0') return false;
  int v = 0;
  for (; *s; s++) {
    if (*s < '0' || *s > '9') return false;
    v = v * 10 + (*s - '0');
    if (v > 999) return false;
  }
  value = v;
  return true;
}

// Parses and runs one protocol v1 command. Runs in loop()
// only. A rejected command changes nothing on screen. Short
// replies: OK ... / ERR CODE.
static void handleBleCommand(const uint8_t *data,
                               size_t length,
                               uint32_t now) {
  if (length == 0 || length > 64) {
    replyBle("ERR TROP_LONG");
    return;
  }
  char cmd[65];
  memcpy(cmd, data, length);
  cmd[length] = '\0';
  while (length > 0 &&
         (cmd[length - 1] == '\n' || cmd[length - 1] == '\r')) {
    cmd[--length] = '\0';
  }
  if (length == 0 || memchr(cmd, '\0', length) != nullptr) {
    replyBle("ERR FORMAT");
    return;
  }

  int urgentIndex;
  const bool urgent =
      strncmp(cmd, "TU:", 3) == 0 || strncmp(cmd, "TUS", 3) == 0 ||
      (cmd[0] == 'M' && parseNumber(cmd + 1, urgentIndex) &&
       urgentIndex >= 31 && urgentIndex <= 43);
  const bool isBroadcast = cmd[0] == 'M' || cmd[0] == 'S' ||
                         cmd[0] == 'T';
  const bool destructive = isBroadcast || cmd[0] == 'X' ||
      cmd[0] == 'A' || cmd[0] == 'R' || cmd[0] == 'N' ||
      cmd[0] == 'P' || cmd[0] == 'B';
  // Basic syntax checked before any timestamping: an invalid
  // command skews neither duplicate nor rate limiting, and
  // ? / L never block the next broadcast.
  int syntaxNumber;
  const bool syntaxOk =
      strcmp(cmd, "?") == 0 || strcmp(cmd, "X") == 0 ||
      strcmp(cmd, "A") == 0 || strcmp(cmd, "R") == 0 ||
      strcmp(cmd, "N") == 0 || strcmp(cmd, "P") == 0 ||
      ((cmd[0] == 'M' || cmd[0] == 'S' || cmd[0] == 'L' ||
        cmd[0] == 'B') && parseNumber(cmd + 1, syntaxNumber)) ||
      (cmd[0] == 'T' && strchr(cmd, ':') != nullptr);
  if (!syntaxOk) { replyBle("ERR FORMAT"); return; }
  // Duplicate: broadcasts only (double-tap, retransmission).
  // Repeated N/P/B/A/X/R are intended gestures, never swallowed.
  if (isBroadcast && strcmp(cmd, lastBleCommand) == 0 &&
      now - lastBleCommandMs < 800) {
    replyBle("OK DOUBLON");
    return;
  }
  // Broadcast/navigation rate limit 120 ms, except STOP, rest
  // and urgents. Brightness and state: separate 120 ms anti-spam.
  if (destructive && !urgent && cmd[0] != 'X' && cmd[0] != 'R' &&
      now - lastBleCommandMs < 120) {
    replyBle("ERR TROP_VITE");
    return;
  }
  static uint32_t lastSoftCommandMs = 0;
  if ((cmd[0] == 'L' || cmd[0] == '?') &&
      now - lastSoftCommandMs < 120) {
    replyBle("ERR TROP_VITE");
    return;
  }
  if (cmd[0] == 'L' || cmd[0] == '?') {
    lastSoftCommandMs = now;
  }
  if (destructive) {
    snprintf(lastBleCommand, sizeof(lastBleCommand),
             "%s", cmd);
    lastBleCommandMs = now;
    neutralizeHeldButtons();
  }

  int n;
  if (strcmp(cmd, "?") == 0) {
    replyBle("OK ETAT");
  } else if (strcmp(cmd, "X") == 0) {
    if (state != State::Rest) showHome(now, true);
    replyBle("OK X");
  } else if (strcmp(cmd, "A") == 0) {
    showHome(now, false);
    lastPressMs = now;
    replyBle("OK A");
  } else if (strcmp(cmd, "R") == 0) {
    customActive = false;
    selectedIndex = -1;
    state = State::Rest;
    stateSince = now;
    stableImageDrawn = false;
    frameForced = true;
    replyBle("OK R");
  } else if (strcmp(cmd, "N") == 0 || strcmp(cmd, "P") == 0) {
    if (customActive) {
      showHome(now, true);
    } else {
      moveSelection(cmd[0] == 'N' ? 1 : -1, now);
    }
    replyBle(cmd[0] == 'N' ? "OK N" : "OK P");
  } else if (cmd[0] == 'M' && parseNumber(cmd + 1, n)) {
    if (n >= MESSAGE_COUNT) { replyBle("ERR INDEX"); return; }
    startBroadcast(n, now);
    char reply[16];
    snprintf(reply, sizeof(reply), "OK M%d", n);
    replyBle(reply);
  } else if (cmd[0] == 'S' && parseNumber(cmd + 1, n)) {
    if (n > 19) { replyBle("ERR INDEX"); return; }
    customText[0] = '\0';
    customLines[0][0] = customLines[1][0] = customLines[2][0] = '\0';
    startCustom(now, false, false, true, n % 10, n >= 10);
    char reply[16];
    snprintf(reply, sizeof(reply), "OK S%d", n);
    replyBle(reply);
  } else if (cmd[0] == 'L' && parseNumber(cmd + 1, n)) {
    if (n > 2) { replyBle("ERR INDEX"); return; }
    setBrightness(n, now, state != State::Rest);
    char reply[16];
    snprintf(reply, sizeof(reply), "OK L%d", n);
    replyBle(reply);
  } else if (cmd[0] == 'B' && parseNumber(cmd + 1, n)) {
    if (n > 5) { replyBle("ERR INDEX"); return; }
    if (customActive) {
      showHome(now, true);
    } else {
      enterPreview(rememberedPositions[(int)BLOCK_ORDER[n]],
                   now);
    }
    char reply[16];
    snprintf(reply, sizeof(reply), "OK B%d", n);
    replyBle(reply);
  } else if (cmd[0] == 'T') {
    // T:text  TU:text  TS<n>:text  TUS<n>:text
    const char *p = cmd + 1;
    bool urgentFlag = false;
    int smiley = -1;
    if (*p == 'U') { urgentFlag = true; p++; }
    if (*p == 'S') {
      p++;
      const char *start = p;
      while (*p >= '0' && *p <= '9') p++;
      char number[4];
      const size_t len = (size_t)(p - start);
      if (len == 0 || len >= sizeof(number) ||
          !parseNumber((memcpy(number, start, len),
                       number[len] = '\0', number), smiley) ||
          smiley > 19) {
        replyBle("ERR FORMAT");
        return;
      }
    }
    if (*p != ':') { replyBle("ERR FORMAT"); return; }
    p++;
    char normalized[64];
    const int normalizedLength = normalizeText(
        (const uint8_t *)p, strlen(p), normalized,
        sizeof(normalized));
    if (normalizedLength == -1) { replyBle("ERR CARACTERE"); return; }
    if (normalizedLength == -2) { replyBle("ERR FORMAT"); return; }
    if (normalizedLength < 0) { replyBle("ERR TEXTE_LONG"); return; }
    if (normalizedLength == 0) { replyBle("ERR TEXTE_VIDE"); return; }
    if (normalizedLength > 32) { replyBle("ERR TEXTE_LONG"); return; }
    int words = 1;
    for (int i = 0; normalized[i]; i++) {
      if (normalized[i] == ' ') words++;
    }
    if (words > 5) { replyBle("ERR TEXTE_LONG"); return; }
    const int composeResult = composeCustomText(normalized);
    if (composeResult == 1) { replyBle("ERR MOT_LONG"); return; }
    if (composeResult != 0) { replyBle("ERR TEXTE_LONG"); return; }
    memcpy(customText, normalized, (size_t)normalizedLength + 1);
    const int finalSmiley = smiley >= 0 ? smiley % 10 : 9;
    const bool smiley3D = smiley >= 10;
    startCustom(now, urgentFlag, true, urgentFlag || smiley >= 0,
                  finalSmiley, smiley3D);
    replyBle(urgentFlag ? "OK TU" : "OK T");
  } else {
    replyBle("ERR FORMAT");
  }
}

// --- NimBLE callbacks: copy + queue, immediate return -------
static void enqueueBle(uint8_t type, uint16_t handle,
                       const uint8_t *data, uint8_t length,
                       uint32_t value) {
  if (bleQueue == nullptr) return;
  BleEvent e;
  memset(&e, 0, sizeof(e));
  e.type = type;
  e.handle = handle;
  e.length = length;
  e.value = value;
  if (data != nullptr && length > 0) {
    memcpy(e.data, data, length);
  }
  if (xQueueSend(bleQueue, &e, 0) != pdTRUE) {
    bleQueueDrops++;  // reported in the snapshot, never silent
  }
}

class BleCommandCallbacks : public NimBLECharacteristicCallbacks {
  void onWrite(NimBLECharacteristic *chr,
               NimBLEConnInfo &info) override {
    NimBLEAttValue v = chr->getValue();
    if (v.length() == 0) return;
    if (v.length() > 64) {
      enqueueBle(6, info.getConnHandle(), nullptr, 0, 0);
      return;
    }
    enqueueBle(0, info.getConnHandle(), v.data(),
               (uint8_t)v.length(), 0);
  }
};

class BleServerCallbacks : public NimBLEServerCallbacks {
  void onConnect(NimBLEServer *srv,
                 NimBLEConnInfo &info) override {
    (void)srv;
    bleKnownHandle = info.getConnHandle();
    enqueueBle(1, info.getConnHandle(), nullptr, 0, 0);
  }
  void onDisconnect(NimBLEServer *srv, NimBLEConnInfo &info,
                    int reason) override {
    (void)srv;
    enqueueBle(2, info.getConnHandle(), nullptr, 0,
               (uint32_t)reason);
  }
  // Code to enter on the phone. Outside the physical pairing
  // window, return a code nobody sees and request disconnect:
  // pairing fails without showing anything on screen.
  //
  uint32_t onPassKeyDisplay() override {
    if ((int32_t)(millis() - pairingWindowUntil) >= 0) {
      enqueueBle(5, bleKnownHandle, nullptr, 0, 0);
      return esp_random() % 1000000;
    }
    const uint32_t code = esp_random() % 1000000;
    enqueueBle(4, 0, nullptr, 0, code);
    return code;
  }
  void onAuthenticationComplete(NimBLEConnInfo &info) override {
    enqueueBle(info.isEncrypted() && info.isAuthenticated()
                   ? 3 : 5,
               info.getConnHandle(), nullptr, 0, 0);
  }
};

static BleCommandCallbacks bleCommandCallbacks;
static BleServerCallbacks bleServerCallbacks;

// Opens the pairing window (physical K1+K4 gesture, or
// first startup with no bond at all).
static void openPairingWindow(uint32_t now) {
  pairingWindowUntil = now + 60000;
  bleOverlay = 1;
  bleOverlayUntil = pairingWindowUntil;
  if (state == State::Rest) showHome(now, false);
  stableImageDrawn = false;
  frameForced = true;
  Serial.println("BLE pairing window open for 60 s");
}

static void eraseBleBonds(uint32_t now) {
  NimBLEDevice::deleteAllBonds();
  if (NimBLEDevice::getNumBonds() != 0) {
    Serial.println("WARNING: bond erase incomplete");
  }
  if (bleConnected && bleServer != nullptr) {
    bleServer->disconnect(bleHandle);
  }
  bleConnected = false;
  bleAuthenticated = false;
  pairingWindowUntil = 0;
  bleOverlay = 3;
  bleOverlayUntil = now + 2000;
  if (state == State::Rest) showHome(now, false);
  stableImageDrawn = false;
  frameForced = true;
  Serial.println("BLE bonds erased");
  publishBleState(nullptr);
}

// BLE handling in loop(): bounded budget per iteration to
// keep 50 frames/second, buttons already handled first
// (they win on simultaneity).
static void handleBle(uint32_t now) {
  if (!bleActive) return;
  // Unauthenticated connection: 15 s max, otherwise it squats
  // the single slot and blocks Georges' phone.
  if (bleConnected && !bleAuthenticated &&
      now - bleConnectedSince > 15000 &&
      bleServer != nullptr) {
    bleServer->disconnect(bleHandle);
    bleConnectedSince = now;  // one request, not a burst
  }
  if (brightnessDirty &&
      now - brightnessDirtySince >= 2000) {
    brightnessDirty = false;
    Preferences prefs;
    if (prefs.begin("panneau", false)) {
      prefs.putUChar("lumin", (uint8_t)brightnessIndex);
      prefs.end();
    }
  }
  BleEvent e;
  int budget = 2;
  while (budget-- > 0 &&
         xQueueReceive(bleQueue, &e, 0) == pdTRUE) {
    if (e.type == 0) {
      // Defense in depth: the stack already protects the write,
      // re-check handle and authentication before executing.
      if (bleConnected && bleAuthenticated && e.handle == bleHandle) {
        handleBleCommand(e.data, e.length, now);
      }
    } else if (e.type == 6) {
      replyBle("ERR TROP_LONG");
    } else if (e.type == 1) {
      if (bleConnected && e.handle != bleHandle) {
        // One phone at a time.
        if (bleServer != nullptr) bleServer->disconnect(e.handle);
      } else {
        bleConnected = true;
        bleHandle = e.handle;
        bleAuthenticated = false;
        bleConnectedSince = now;
        if (bleServer != nullptr) {
          bleServer->updateConnParams(e.handle, 24, 48, 0, 400);
        }
        stableImageDrawn = false;
        frameForced = true;
        Serial.println("BLE connected, authentication in progress");
        publishBleState(nullptr);
      }
    } else if (e.type == 2) {
      if (bleConnected && e.handle == bleHandle) {
        bleConnected = false;
        bleAuthenticated = false;
        // The current broadcast finishes normally, buttons stay
        // in charge, nothing waits for the phone.
        showBleLabel("BLE NON", now);
        stableImageDrawn = false;
        frameForced = true;
        Serial.println("BLE disconnected");
        publishBleState(nullptr);
      }
    } else if (e.type == 3) {
      if (!bleConnected || e.handle != bleHandle) continue;
      bleAuthenticated = true;
      showBleLabel("BLE OK", now);
      pairingWindowUntil = 0;
      if (bleOverlay == 1 || bleOverlay == 2) {
        bleOverlay = 0;
        stableImageDrawn = false;
        frameForced = true;
      }
      Serial.print("BLE authenticated, free heap=");
      Serial.println(ESP.getFreeHeap());
      publishBleState("EVT AUTH");
    } else if (e.type == 4) {
      blePairingCode = e.value;
      bleOverlay = 2;
      bleOverlayUntil = now + 60000;
      if (state == State::Rest) showHome(now, false);
      stableImageDrawn = false;
      frameForced = true;
    } else if (e.type == 5) {
      if (bleServer != nullptr) bleServer->disconnect(e.handle);
      // Dead code removed from the screen, back to waiting if
      // the window is still open.
      if (bleOverlay == 2) {
        bleOverlay = (int32_t)(now -
                               pairingWindowUntil) < 0 ? 1 : 0;
        bleOverlayUntil = pairingWindowUntil;
        stableImageDrawn = false;
        frameForced = true;
      }
    }
  }
  // Advertising safety net: if the stack does not restart
  // advertising after a disconnect, restart it.
  static uint32_t lastAdvCheck = 0;
  if (!bleConnected && now - lastAdvCheck > 5000) {
    lastAdvCheck = now;
    NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
    if (adv != nullptr && !adv->isAdvertising()) {
      NimBLEDevice::startAdvertising();
    }
  }
  // Spontaneous state change (buttons, end of broadcast):
  // the app sees it live.
  if (bleConnected &&
      (snapshotState != (int)state ||
       snapshotIndex != selectedIndex ||
       snapshotBrightness != brightnessIndex ||
       snapshotStep != broadcastStep)) {
    snapshotStep = broadcastStep;
    publishBleState("EVT ETAT");
  }
  // Overlay over: redraw the screen underneath.
  static bool overlayVisible = false;
  const bool overlayActive = bleOverlay != 0 &&
                            now < bleOverlayUntil;
  if (overlayVisible && !overlayActive) {
    // After BLE EFFACE, the pairing window opens: chain into
    // it without redoing the combo.
    if (bleOverlay == 3) {
      openPairingWindow(now);
    } else {
      bleOverlay = 0;
    }
    stableImageDrawn = false;
    frameForced = true;
  }
  overlayVisible = overlayActive;
}

// BLE init, last in setup(): home and buttons must work
// even if BLE fails.
static void startBle() {
  bleQueue = xQueueCreate(8, sizeof(BleEvent));
  if (bleQueue == nullptr) {
    Serial.println("WARNING: BLE queue unavailable, "
                   "buttons only");
    return;
  }
  if (!NimBLEDevice::init("NELO")) {
    Serial.println("WARNING: BLE init failed, buttons only");
    return;
  }
  NimBLEDevice::setMTU(247);
  NimBLEDevice::setPower(3);  // +3 dBm, phone inside the car
  NimBLEDevice::setSecurityAuth(true, true, true);
  NimBLEDevice::setSecurityIOCap(BLE_HS_IO_DISPLAY_ONLY);
  bleServer = NimBLEDevice::createServer();
  if (bleServer == nullptr) return;
  bleServer->setCallbacks(&bleServerCallbacks);
  bleServer->advertiseOnDisconnect(true);
  NimBLEService *svc = bleServer->createService(
      "50414E4E-0001-4000-8000-00805F9B34FB");
  if (svc == nullptr) return;
  NimBLECharacteristic *cmdChr = svc->createCharacteristic(
      "50414E4E-0002-4000-8000-00805F9B34FB",
      NIMBLE_PROPERTY::WRITE | NIMBLE_PROPERTY::WRITE_ENC |
          NIMBLE_PROPERTY::WRITE_AUTHEN,
      64);
  if (cmdChr == nullptr) return;
  cmdChr->setCallbacks(&bleCommandCallbacks);
  bleStateChr = svc->createCharacteristic(
      "50414E4E-0003-4000-8000-00805F9B34FB",
      NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::NOTIFY |
          NIMBLE_PROPERTY::READ_ENC | NIMBLE_PROPERTY::READ_AUTHEN,
      192);
  if (bleStateChr == nullptr) return;
  NimBLECharacteristic *infoChr = svc->createCharacteristic(
      "50414E4E-0004-4000-8000-00805F9B34FB",
      NIMBLE_PROPERTY::READ | NIMBLE_PROPERTY::READ_ENC |
          NIMBLE_PROPERTY::READ_AUTHEN,
      64);
  if (infoChr == nullptr) return;
  infoChr->setValue("NELO;fw=5.0;proto=1;cat=44;"
                    "msg=44;smiley=20");
  svc->start();
  NimBLEAdvertising *adv = NimBLEDevice::getAdvertising();
  if (adv == nullptr) return;
  adv->enableScanResponse(true);
  adv->setName("NELO");  // name in scan response
  adv->addServiceUUID("50414E4E-0001-4000-8000-00805F9B34FB");
  adv->setMinInterval(160);    // 100 ms
  adv->setMaxInterval(320);    // 200 ms
  if (!NimBLEDevice::startAdvertising()) {
    Serial.println("WARNING: BLE advertising failed, "
                   "buttons only");
    return;
  }
  bleActive = true;
  publishBleState(nullptr);
  Serial.print("BLE ready: NELO, bonds=");
  Serial.print(NimBLEDevice::getNumBonds());
  Serial.print(", free heap=");
  Serial.println(ESP.getFreeHeap());
  if (NimBLEDevice::getNumBonds() == 0) {
    // Automatic window on the very first startup only, never
    // at every power-up without a bond: the code faces the
    // rear, pairing while parked only.
    Preferences prefs;
    bool alreadyShown = true;
    if (prefs.begin("panneau", false)) {
      alreadyShown = prefs.getBool("fenetreAuto", false);
      if (!alreadyShown) prefs.putBool("fenetreAuto", true);
      prefs.end();
    }
    if (!alreadyShown) openPairingWindow(millis());
  }
}

// ============================================================
// 8. SETUP AND LOOP
// ============================================================

void setup() {
  Serial.begin(115200);

  pinMode(TFT_BLK, OUTPUT);
  analogWrite(TFT_BLK, brightnessCurrent);
  for (int i = 0; i < 4; i++) pinMode(buttons[i].pin, INPUT_PULLUP);

  SPI.begin(TFT_SCL, -1, TFT_SDA, TFT_CS);
  display.initR(INITR_BLACKTAB);
  display.setRotation(1);  // landscape 160x128
  display.setSPISpeed(27000000);  // fast full-screen blit; lower to 16000000 if artifacts appear
  display.setTextWrap(false);
  display.fillScreen(COLOR_BACKGROUND);

  // Double buffer: 160 x 128 x 2 bytes = 40,960 bytes.
  frameBuffer = new GFXcanvas16(SCREEN_W, SCREEN_H);
  if (frameBuffer == nullptr || frameBuffer->getBuffer() == nullptr) {
    delete frameBuffer;
    frameBuffer = nullptr;
    Serial.println("WARNING: frame buffer allocation failed, "
                   "direct drawing (less smooth, still functional)");
  } else {
    frameBuffer->setTextWrap(false);
    Serial.println("Double buffer active (40960 bytes)");
  }

  // Remembered brightness (day by default on first use).
  {
    Preferences prefs;
    if (prefs.begin("panneau", true)) {
      const uint8_t stored = prefs.getUChar("lumin", 0);
      prefs.end();
      if (stored <= 2) {
        brightnessIndex = stored;
        brightnessTarget = BRIGHTNESS_LEVELS[stored];
        brightnessCurrent = BRIGHTNESS_LEVELS[stored];
        brightnessStart = BRIGHTNESS_LEVELS[stored];
        analogWrite(TFT_BLK, brightnessCurrent);
      }
    }
  }

  smileyReset(smileyState);
  for (int i = 0; i < 6; i++) {
    rememberedPositions[i] = firstOfBlock(BLOCK_ORDER[i]);
  }
  homeHelpUntil = millis() + HOME_HELP_MS;
  lastPressMs = millis();
  showHome(millis(), false);
  startBle();
  Serial.print("NELO messages + smileys + BLE ready: ");
  Serial.print(MESSAGE_COUNT);
  Serial.println(" messages, K1 back, K2 forward, "
                 "K3 block, K4 home/brightness");
}

void loop() {
  const uint32_t now = millis();
  updateBrightnessRamp(now);
  handleButtons(now);
  handleScrolling(now);
  handleBle(now);
  advanceBroadcast(now);
  handleDeadlines(now);

  // 50 frames/second cadence, plus immediate draw after every
  // action (preview visible within <= 50 ms). Between frames,
  // the loop keeps reading the buttons.
  static uint32_t nextFrame = 0;
  if (frameForced ||
      (int32_t)(now - nextFrame) >= 0) {
    nextFrame = now + FRAME_INTERVAL_MS;
    frameForced = false;
    drawFrame(now);
  }
}
