# Flashing NELO firmware

Primary path: the **web flasher page**. No Arduino IDE, no libraries to
install, no board settings to pick. Georges' only gestures are: plug the
ESP32 in, open the page in Chrome, click Connect, pick the port, click
Install.

Why this path exists: Georges' Windows laptop is paired with the
assistant, but that pairing gives **no computer control and no file
access** — nobody can drive his Arduino IDE for him. The web flasher
removes the IDE from the loop entirely: GitHub Actions compiles the
pinned firmware and publishes it, and the browser writes it to the board
over Web Serial.

Frank status: **the page cannot be live-tested until the repository is
pushed and GitHub Pages is enabled.** Everything below is built and
validated off-line (manifest JSON, workflow YAML); the first real flash
is also the first end-to-end test of this path. The Arduino IDE fallback
at the bottom stays valid if the page misbehaves.

## Primary path — web flasher (Chrome on Windows)

URL, once Pages is enabled and the first deploy has run:

```
https://gpanu.github.io/NELO/web-flasher/
```

Requirements, no exceptions:

- **Chrome or Edge on the Windows computer.** Web Serial does not exist
  in Safari, Firefox, or any iPhone browser — flashing from the iPhone
  is impossible. The phone's job starts after flashing (pairing test
  below).
- **The https page above.** Web Serial requires a secure context: the
  GitHub Pages https URL works, a downloaded copy opened as `file://`
  does not.
- A USB-C **data** cable (some cables only carry power).

Before plugging in, the one safety check, out loud: **TFT VCC = 3V3,
never 5V**; TFT GND = GND; the 5V pin stays empty. Plugging in USB
powers the board, so the check comes before the cable.

Exact gestures:

1. Plug the ESP32 into the computer with the USB-C cable. The board has
   two USB-C ports: **USB** (native USB) and **UART** (serial bridge).
   Either can flash; use whichever one appears in step 3.
2. Open the flasher URL in Chrome.
3. Click **Connect**.
4. Pick the ESP32 port in Chrome's list, then click **Connect** in that
   list. (If no port appears, see troubleshooting.)
5. Click **Install NELO** and confirm. If asked about erasing, choose
   erase — Phase 1 installs are clean installs (see "Erase prompt"
   below).
6. Wait until the page says the installation is complete. Do not unplug
   during the write.
7. The panel restarts on its own and shows its home screen. If the
   screen stays white or blue, press **RST** once on the board — it can
   stay in flashing mode after an install.

Then run the pairing test below before calling the flash good.

### Erase prompt

The manifest sets `new_install_prompt_erase: true`, so a new install
offers to erase the whole flash first. For Phase 1 this is deliberate:
the board may carry an older sketch, old BLE bonds, or a different
partition layout, and a clean erase makes the first BLE pairing behave
exactly like the documented first-startup flow (automatic 60 s pairing
window, no stale bond). The cost is losing remembered settings such as
brightness and any existing phone bond — acceptable, and even desired,
while the firmware is still changing. Revisit this if a future release
must preserve bonds across updates.

Improv is disabled in the manifest (`improv: false`,
`new_install_improv_wait_time: 0`): NELO has no Wi-Fi provisioning, so
the installer must not wait for an Improv response after flashing.

## Enabling GitHub Pages (one time, after the first push)

The workflow `.github/workflows/pages.yml` builds the firmware, merges
it into `nelo-merged.bin`, and deploys `web-flasher/` to Pages. It runs
on pushes to `main` touching `firmware/**` or `web-flasher/**`, and on
manual dispatch. No secrets are used.

One-time setup, in the GitHub web UI:

1. Push the repository to `main` (or merge to `main`).
2. Open https://github.com/gpanu/NELO in a browser.
3. Go to **Settings → Pages**.
4. Under **Build and deployment → Source**, choose **GitHub Actions**.
5. Go to the **Actions** tab and run **Pages (web flasher)** once with
   **Run workflow** (or push any firmware/web-flasher change).
6. Wait for both jobs (build, then deploy) to go green.
7. Open https://gpanu.github.io/NELO/web-flasher/ in Chrome and check
   the Connect button renders.

Check to confirm at setup time: **free GitHub Pages requires a public
repository** on the Free plan; a private repository needs a paid plan
(Pro/Team/Enterprise) for Pages. If NELO stays private on a free
account, Pages will refuse to enable — then either the repo goes public
(Georges' decision; the catalog and handoff become world-readable) or
flashing falls back to the Arduino IDE path below. Do not assume; check
the plan and the repo visibility when enabling.

Also note: the published page and `nelo-merged.bin` are public to anyone
with the URL once Pages is on. The firmware contains no secrets or
personal data, so this is acceptable, but it is a deliberate consequence
of the web-flasher path.

## After flashing — pairing test with nRF Connect

A flash is only proven once the panel pairs and answers. Short version
(full 23-step reference test: `firmware/README.md`, "Pairing test with
nRF Connect"):

1. Check the home screen on the TFT. If black, press K4 once.
2. First startup after an erase opens the pairing window automatically
   for 60 s; otherwise hold **K1+K4 together 2 s** to open it. The
   screen shows the pairing window.
3. On the iPhone, open nRF Connect, Scanner tab, tap **CONNECT** next
   to **NELO**.
4. Expand the NELO service, enable notifications on the state
   characteristic (`...0003`).
5. Write `?` to the command characteristic (`...0002`); the TFT shows a
   6-digit code; type it on the iPhone when asked.
6. Write `M0` — the first catalog message broadcasts. Write `X` — it
   stops cleanly. Write `M31` — urgent message with yellow brackets.
7. Disconnect mid-broadcast once and reconnect: no code asked again,
   state coherent, nothing re-broadcast.

Record the result (heap line on serial if available, MTU, any RST press
needed, which USB-C port worked) in `docs/validation.md` — first real
flash evidence belongs there, not in chat memory.

## Fallback — Arduino IDE on Windows

If the page is not live yet, Pages cannot be enabled, or the browser
path fails: flash from the Arduino IDE exactly as documented in
[`firmware/README.md`](../firmware/README.md) ("With the Arduino IDE
(Windows)"). Summary of the pinned settings — the README is the
reference, do not improvise from this summary:

- ESP32 core **3.3.x** (3.3.13 pinned in CI), board **ESP32S3 Dev
  Module**.
- **NimBLE-Arduino 2.6.1 exactly**, Adafruit GFX, Adafruit ST7735.
- Flash Size **16MB**, PSRAM **OPI PSRAM**, USB CDC On Boot **Enabled**,
  Partition Scheme **Huge APP**.
- Open `firmware/nelo/nelo.ino` (headers stay in the same folder), pick
  the COM port, Upload. White/blue screen afterwards = press RST once.

## Troubleshooting

| Problem | Likely cause | Fix |
|---|---|---|
| No port in Chrome's list | Wrong USB-C port, or charge-only cable | Try the board's other USB-C port (USB vs UART); try a known data cable |
| Still no port | Board not in flashing mode | Hold **BOOT** while plugging in, keep holding 2 s, release, click Connect again |
| Port listed but busy / access denied | Arduino IDE or serial monitor holds the port | Close the IDE and any serial monitor, then Connect again |
| "Browser unsupported" message | Safari, Firefox, or iPhone browser (no Web Serial) | Use Chrome or Edge on the Windows computer |
| Page opened from a local file does nothing | Web Serial needs a secure context | Use the https Pages URL, never `file://` |
| Install interrupted / wrong port picked | Cable bumped, wrong device chosen | Unplug, plug back in, redo the steps with erase — a fresh install fixes a half-written board |
| Screen white/blue after install | Board stayed in flashing (download) mode | Press **RST** once |
| Panel boots but phone will not pair | Stale bond from a previous firmware | Reinstall with erase, or hold K1+K4 5 s to erase bonds and "Forget This Device" on the iPhone |
| Pages deploy fails in Actions | Pages not enabled, or private repo on free plan | Settings → Pages → Source: GitHub Actions; check repo visibility/plan (see above) |

## How the pieces fit (for whoever maintains this)

- `web-flasher/index.html` — ESP Web Tools install button
  (`esp-web-tools@10` from unpkg, pinned major), English UI, the five
  steps and troubleshooting above.
- `web-flasher/manifest.json` — one build, `chipFamily: ESP32-S3`, one
  part: `nelo-merged.bin` at offset 0, erase prompt on, Improv off.
- `.github/workflows/pages.yml` — compiles with the pinned
  `firmware/nelo/sketch.yaml` profile (`nelo`), merges bootloader (0x0),
  partition table (0x8000), `boot_app0` (0xe000) and the application
  (0x10000) with esptool into `site/web-flasher/nelo-merged.bin`, stages
  the page next to it, deploys to Pages. The merged binary is a build
  artifact: it is never committed to the repository.
