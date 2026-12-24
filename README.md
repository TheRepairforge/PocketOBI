<div align="center">

<img src="docs/logo.png" alt="PocketOBI logo" width="480">

**A standalone, screen-based reader and diagnostic tool for Makita LXT (18V) batteries** — no PC required.

[![Release](https://img.shields.io/github/v/release/TheRepairforge/PocketOBI?label=release&color=2f81f7)](https://github.com/TheRepairforge/PocketOBI/releases)
[![License: PolyForm Noncommercial 1.0.0](https://img.shields.io/badge/license-PolyForm--NC--1.0.0-blue)](LICENSE)
[![Platform](https://img.shields.io/badge/platform-ESP32--C3%20%7C%20CYD%20%7C%20ES3C28P-lightgrey)](#wiring)
[![Build with](https://img.shields.io/badge/build-Arduino%20%7C%20PlatformIO-blue)](#build--flash)
[![Ko-fi](https://img.shields.io/badge/Ko--fi-support%20the%20project-ff5e5b?logo=ko-fi&logoColor=white)](https://ko-fi.com/therepairforge)

[Website](https://therepairforge.github.io/makita-lxt/) · [What it does](#what-it-does) · **[Build guide](docs/BUILD_GUIDE.md)** · [Parts](#parts) · [Status](#status) · [The verdict](#the-verdict) · [Wiring](#wiring) · [Unlock](#unlock--repair) · [Enclosure](#enclosure) · [Build](#build--flash) · [License](LICENSE)

</div>

---

A handheld reader for **Makita LXT** battery packs: a small box with a screen, no PC needed. It shows cell voltages,
temperatures, charge count and lock state, and ends in one verdict, so a still-good pack held back by a false lockout
is not thrown away, while a real fault is reported honestly.

**→ Want one? [Build it with the step-by-step guide](docs/BUILD_GUIDE.md).**

It is a standalone client for the Makita protocol documented by
[Open Battery Information](https://github.com/mnh-jansson/open-battery-information) (Martin Jansson, MIT).

> **Not affiliated with or endorsed by Makita.** "Makita", "LXT" and the BL model names are trademarks of their
> owner, used here only to describe pack compatibility.

## What it does

[![PocketOBI v2 on YouTube](https://img.youtube.com/vi/8Qe2dTXrJ8g/maxresdefault.jpg)](https://youtu.be/8Qe2dTXrJ8g)

[**Your Makita battery remembers everything you did to it!**](https://youtu.be/8Qe2dTXrJ8g): the tool at work, and how
to build it. The first video, [three locked batteries](https://youtu.be/57KsQQ7-Qd0), explains how it all started.

- **Reads** the pack: each cell, both temperatures, charge count, wear counters, model, date and serial number.
- **Decides:** one verdict, in colour, and what to do next.
- **Unlocks** a pack held back by a false lockout, after a confirmation, then reads it again to check.
- **Connects to a PC** when you want one: it doubles as a USB adapter for Open Battery Information or PackScope.

## Build one

**→ [The build guide](docs/BUILD_GUIDE.md)**: every step in order, from bare board to first reading, with a check
at the end of each step. Three paths: the carrier board with its printed case, a CYD, or an ES3C28P.

- **To print or keep offline:** the same guide as a [PDF](https://github.com/TheRepairforge/PocketOBI/releases/download/v2.10.3/PocketOBI-Makita-Build-Guide.pdf).
- **How to build it, on video:** [from parts to first power-up](https://youtu.be/8Qe2dTXrJ8g?t=238).
- **Flash it from your browser** (Chrome or Edge on a computer): <https://therepairforge.github.io/pocketobi/#flash>
- **A pack that does not read?** [TROUBLESHOOTING.md](TROUBLESHOOTING.md)
- **On a PC:** [PackScope](https://github.com/TheRepairforge/PackScope/releases/latest) reads packs over the PC bridge
  and keeps a history of every reading.
- Support the project: [Ko-fi](https://ko-fi.com/therepairforge).

> ⚠️ **Safety first.** These packs contain lithium cells and up to about 21 V on `B+`. **Never connect `B+` to the
> ESP32.** The unlock only helps a pack whose cells are actually healthy: forcing a pack with a bad cell back
> into service is a fire risk. Use this tool at your own risk.

## Parts

The AliExpress and FNIRSI links below are affiliate links: buying through them supports the project, at no extra
cost to you. The [build guide](docs/BUILD_GUIDE.md) says which part goes where.

**Carrier board (path A)**
- The board: [PocketOBI Makita carrier on PCBWay](https://www.pcbway.com/project/shareproject/PocketOBI_Makita_18V_LXT_battery_diagnostic_tool_ESP32_C3_carrier_PCB_d090f32a.html) (Gerbers attached; fabricated and bench-validated)
- [ESP32-C3 SuperMini](https://s.click.aliexpress.com/e/_c39VtIA1)
- [2.4" ST7789 TFT + EC11 rotary encoder](https://s.click.aliexpress.com/e/_c3gDEVBj) module
- [JST-PH 6-pin connector](https://s.click.aliexpress.com/e/_c3kkkGFF); optional [2-pin screw terminal, 3.5 mm](https://s.click.aliexpress.com/e/_c3J44jCH)

**Other boards:** a CYD (path B) or an ES3C28P (path C) replaces all four.

**Battery side** (every board)
- Two [470 Ω resistors](https://s.click.aliexpress.com/e/_c3J3db6b)
- [Makita battery connector](https://s.click.aliexpress.com/e/_c3kjHXSd), with its six-wire lead
- One flat male terminal, [7.8 mm](https://s.click.aliexpress.com/e/_c3p1OCxj) or [6.3 mm](https://s.click.aliexpress.com/e/_c4aShGcH)

**Case** (carrier board)
- The printed case: see [Enclosure](#enclosure)
- Eight [M3 brass threaded inserts](https://s.click.aliexpress.com/e/_c3JQ7a4D), M3 × L5 × OD4, and [M3 screws](https://s.click.aliexpress.com/e/_c37s8yDR): six of 16 mm, two of 10 mm

**Tools**
- A soldering iron with a fine tip ([FNIRSI HS-03, portable](https://www.fnirsi.com/products/hs-03?sca_ref=12258778.elt3r1xkqk7sL7sV&utm_source=af&utm_medium=12258778&utm_campaign=standard-affiliate-commission)), [solder](https://s.click.aliexpress.com/e/_c4BJj91Z), [flux](https://s.click.aliexpress.com/e/_c322KCTX)
- A [multimeter](https://s.click.aliexpress.com/e/_c3dXrpSX); optional: a [crimping tool](https://s.click.aliexpress.com/e/_c3p0vHRr)

## Status

Validated on real **BL18xx** packs. 14.4 V packs are read only. The BMS generation is detected on its own; the older
**F0513** type can be read, not unlocked. What changed, version by version: [CHANGELOG.md](CHANGELOG.md).

| Board | Input | State |
|---|---|---|
| ESP32-C3 + 2.4" TFT + encoder | knob | the reference build |
| [CYD](#alternative-board-cyd-esp32-2432s028r) (ESP32-2432S028R) | touch | supported |
| [ES3C28P](#alternative-board-es3c28p-esp32-s3) (ESP32-S3) | touch | supported |
| [ESP32-S3-DevKitC-1 + ST7796U](#alternative-board-esp32-s3-devkitc-1--st7796u--gt911-35-480x320) | touch | contributed, tested by its author |

**Languages:** English, French, German, Spanish, Polish, Russian and Bulgarian in the standard build; English, Japanese,
Korean, Vietnamese, Simplified and Traditional Chinese in the [Asia build](#asia-build).
**The Korean text is still a first draft that no native speaker has reviewed.** If you read it, or want to correct
another language, [open an issue](../../issues/new?template=translation.yml), no Git needed; the rules are in
[docs/TRANSLATING.md](docs/TRANSLATING.md).

Test reports are very welcome, especially from packs that do not read.

## The verdict

One verdict, computed in one place and shown the same way on every screen. The first line that applies wins:

| Verdict | When |
|---|---|
| **HARDWARE FIX** (red) | a cell under 2.0 V, more than 0.30 V between cells, or a temperature sensor stuck at an impossible value |
| **UNLOCK** (yellow) | the charger lock is set. **RESET ERROR** when only the error flag is left; **LOCKED** on a 14.4 V pack, which is never written to |
| **POSSIBLE HW FIX** (orange) | a cell between 2.0 and 2.5 V, or two temperature sensors more than 10 °C apart |
| **HEALTHY** (green) | none of the above |

A red verdict blocks the unlock. The Repair screen names the cell group or the sensor at fault.

## Wiring

The [build guide](docs/BUILD_GUIDE.md) wires it step by step; these tables are the reference.

[<img src="docs/wiring.png" alt="PocketOBI wiring diagram" width="560">](docs/wiring.png)

**Display + encoder module (2-in-1 TFT + EC11):**

| ESP32-C3 | Module pin | Role |
|---|---|---|
| GPIO0  | SCL  | SPI clock |
| GPIO1  | SDA  | SPI data (MOSI) |
| GPIO10 | RES  | reset |
| GPIO20 | DC   | data / command select |
| GPIO21 | CS   | chip select (active low) |
| 3.3 V  | VCC  | logic power |
| 3.3 V  | BLK  | backlight (or leave unconnected = always on) |
| GND    | GND  | ground |
| GPIO5  | A    | encoder phase A |
| GPIO6  | B    | encoder phase B |
| GPIO7  | PUSH | encoder push button |
| GPIO2  | KO   | secondary button (short = back, long = home) |

**Battery adapter (Makita LXT connector):**

| ESP32-C3 | Battery pin | Role |
|---|---|---|
| GPIO3 + 470 Ω pull-up to 3.3 V | Pin 2 — **DATA** | OneWire data |
| GPIO4 + 470 Ω pull-up to 3.3 V | Pin 6 — **ENABLE** | enable (active high) |
| GND | main **B-** terminal | ground (sturdier than signal pin 5; same ground) |
| — | Pin 1 — **B+ (18 V)** | **NEVER CONNECT** |

Notes:
- **Pull-ups:** **470 Ω** is the bench-validated value: on 3.3 V logic the pack
  loads the DATA line near the input threshold, and 4.7 kΩ was marginal with
  breadboard wiring. 4.7 kΩ (the upstream OBI value) should be fine with short,
  clean wiring. ENABLE is a driven output; 470 Ω there just keeps a single-value BOM.
- ⚠️ **Identify DATA/ENABLE by the ESP32 silkscreen labels ("3" / "4"), not by
  the adapter's connector position.** Some AliExpress adapters number their orange
  connector from the opposite end, so DATA can land on what looks like "plot 6"
  and ENABLE on "plot 2". Wrong plots = no comms (present = 0, all-`FF`/`00`).
- Power the tool from **USB-C**, never from the Makita pack (B+ is 18 V, and the
  BMS can cut its own output on error).

The carrier board routes all of this for you. Its fabrication files (Gerbers, schematic PDF, BOM) and ordering notes are in
[`hardware/`](hardware/); the pinout reference is in [HARDWARE.md](HARDWARE.md).

### Alternative board: CYD (ESP32-2432S028R)

Since v2.2 the firmware also builds for the "Cheap Yellow Display" (dual-USB / ST7789
revision, XPT2046 resistive touch). Same logic, same screens; the UI is driven by
touch instead of the encoder, with on-device touch calibration (Settings > Calibrate).
The ESP32-C3 build above remains the reference product.

The whole pack connection fits on the CYD's 4-pin **CN1** header:

| CN1 | Battery pin | Role |
|---|---|---|
| IO22 + 470 Ω pull-up to 3V3 | Pin 2 — **DATA** | OneWire data |
| IO27 + 470 Ω pull-up to 3V3 | Pin 6 — **ENABLE** | enable (active high) |
| GND | main **B-** terminal | ground |
| 3V3 | — | feeds the two pull-ups |
| — | Pin 1 — **B+ (18 V)** | **NEVER CONNECT** |

Step-by-step guide (build, flash, wiring, first read): [docs/CYD_GUIDE.md](docs/CYD_GUIDE.md).
Board selection and build notes: [CYD_NOTES.md](CYD_NOTES.md).

### Alternative board: ES3C28P (ESP32-S3)

Since v2.6 the firmware also builds for the LCDWiki **ES3C28P**, a 2.8" ESP32-S3 board with an
ILI9341V panel and FT6336G **capacitive** touch. Same logic and screens as the CYD, driven by touch;
Settings > Calibrate is there if taps land off target. The board has a LiPo charger and a battery
socket, but running it from a cell instead of USB is not tested yet (it would not show the battery level).
Thanks to the community tester of [discussion #22](https://github.com/TheRepairforge/PocketOBI/discussions/22)
who brought it up and tested every early build.

No single socket carries both the bus and 3.3 V, so the pack lead takes two of the board's
1.25 mm sockets: DATA and ENABLE from **Expand**, 3.3 V and GND from **I2C** (pin 1 = the triangle
on the silkscreen).

| ES3C28P socket | Battery pin | Role |
|---|---|---|
| Expand pin 1, IO2 + 470 Ω pull-up to 3.3V | Pin 2 — **DATA** | OneWire data |
| Expand pin 2, IO3 + 470 Ω pull-up to 3.3V | Pin 6 — **ENABLE** | enable (active high) |
| I2C pin 2, GND | main **B-** terminal | ground |
| I2C pin 1, 3.3V | — | feeds the two pull-ups |
| — | Pin 1 — **B+ (18 V)** | **NEVER CONNECT** |

Leave the I2C socket's IO15 / IO16 alone: they are the touch controller's bus. Never use the UART
socket's 5V for the pull-ups.

### Alternative board: ESP32-S3-DevKitC-1 + ST7796U + GT911 (3.5", 480x320)

The firmware also builds for an **ESP32-S3-DevKitC-1** with a generic 3.5" **ST7796U** 320x480 SPI module
and its **GT911** capacitive touch (`pio run -e s3-st7796u`, Asia build `s3-st7796u-asia`). Touch only, the UI
uses the whole 480x320 panel; Settings > Calibrate is there if taps land off target. Contributed and tested
on one board by yukonx ([issue #43](https://github.com/TheRepairforge/PocketOBI/issues/43)); not tested by us
yet. From 2.10.0 the Release has its images (`PocketOBI-v<version>-s3-st7796u.bin`, `-s3-st7796u-asia.bin`, flash
at 0x0); the web flasher has no button for it.

| Function | ESP32-S3 GPIO | Note |
|---|---|---|
| Battery pin 2, **DATA** | 2 | + 470 Ω pull-up to 3V3 |
| Battery pin 6, **ENABLE** | 3 | + 470 Ω pull-up to 3V3 |
| Battery **B-** | GND | ground |
| Battery pin 1, **B+ (18 V)** | — | **NEVER CONNECT** |
| TFT CS / DC / RST | 10 / 9 / 14 | |
| TFT MOSI / SCLK | 11 / 12 | no MISO |
| TFT backlight | 4 | the module switches it high-side: LOW = on |
| Touch SDA / SCL / INT / RST | 42 / 41 / 40 / 15 | RST is the pad marked "CPT_CS" on the module |

- **The module ships in 8-bit parallel mode.** For SPI, populate R7 and R10 (0 Ω) and remove R11 and R12
  (check against your module: the silkscreen differs between sellers), and feed its VCC from **5 V**.
- **DATA and ENABLE are on GPIO2 and GPIO3.** Up to 2.9.x they were on GPIO45 and GPIO46, strapping pins
  that the pull-ups held high at reset (GPIO45 high can select a 1.8 V flash supply). GPIO2 and GPIO3 are
  also the module's DB1 and DB4 parallel data lines, unused in SPI mode: leave the module's DB pins
  unconnected. GPIO3 only matters at reset on a chip whose JTAG-select eFuse has been burnt, which a stock
  DevKitC-1 does not have.

## Unlock / repair

Step by step: [the build guide, step 11](docs/BUILD_GUIDE.md#11-the-unlock). What it does to the battery:

Some packs refuse to charge even though their cells are healthy and balanced:
the BMS stores a frame that trips the charger's lock. The Makita charger only
validates **three** fields of the 32-byte frame:

- **nybble 34** (byte 17, low) — the charger lock, must be `0`;
- **CS0** (nybble 41) — `sum(nybbles 0–15) & 0x0F`;
- **CS2** (nybble 43) — `sum(nybbles 32–40) & 0x0F`.

The status byte (byte 19, e.g. `0xA5`) and the reported temperatures are **not**
part of that check. The battery's own internal lock additionally checks **CS1**
(nybbles 16–31, per the rosvall protocol docs), so the repair recomputes all
three checksums. The Unlock / repair menu entry clears nybble 34, recomputes
CS0/CS1/CS2, writes the frame back (arm → write → store) and clears the internal
error register. The failure code (nybble 40, e.g. `0xF` = dead) is **never**
cleared — a genuinely dead pack is not forced back into service. Manufacturing/status bytes are never touched, and if the frame
is already valid no write is performed.

> ⚠️ This **writes to the BMS flash** and is gated behind a confirmation screen.
> It only clears a *false* charger lockout on an otherwise-healthy pack; it never
> overrides the BMS's own fault protection. Never use it to force a pack with a
> bad or low cell back into service.

## Enclosure

The 3D-printable case for the carrier board is on Printables; the STL files are not committed here:
**[PocketOBI – Makita 18V LXT Battery Diagnostic Tool](https://www.printables.com/model/1833871-pocketobi-makita-18v-lxt-battery-diagnostic-tool-c)**.
No printer? The same parts are a [ready-to-order PCBWay project](https://www.pcbway.com/project/shareproject/PocketOBI_enclosure_3D_printed_case_for_the_Makita_18V_LXT_battery_diagnostic_cb6f891f.html).

## Build & flash

### Flash a prebuilt binary (no build)

Easiest: the [web flasher](https://therepairforge.github.io/pocketobi/#flash) flashes the latest
release over USB from Chrome or Edge on a computer, nothing to install.

Or by hand: each [release](https://github.com/TheRepairforge/PocketOBI/releases/latest) carries one
merged image per board and language, flashed at address `0x0`:

| File | Board |
|---|---|
| `PocketOBI-vX.Y.Z-esp32-c3.bin` | ESP32-C3 (the reference product) |
| `PocketOBI-vX.Y.Z-cyd.bin` | CYD (ESP32-2432S028R) |
| `PocketOBI-vX.Y.Z-esp32-c3-asia.bin` / `-cyd-asia.bin` | Same boards, Asia build (EN / JA / KO / VI, + ZH from v2.6.0, + TW from v2.7.0; `-ja` up to v2.3.1) |
| `PocketOBI-vX.Y.Z-cyd-ili9341.bin` | CYD fitted with an ILI9341 panel (mirrored image on the plain CYD build, see the [CYD guide](docs/CYD_GUIDE.md)) |
| `PocketOBI-vX.Y.Z-es3c28p.bin` | ES3C28P (ESP32-S3), EN / FR / DE / ES / VI, from v2.6.0 |

```bash
pip install esptool
esptool --chip esp32c3 write_flash 0x0 PocketOBI-vX.Y.Z-esp32-c3.bin   # ESP32-C3
esptool --chip esp32 write_flash 0x0 PocketOBI-vX.Y.Z-cyd.bin          # CYD
esptool --chip esp32s3 write_flash 0x0 PocketOBI-vX.Y.Z-es3c28p.bin    # ES3C28P
```

A merged image flashed this way resets the saved settings (language, flip, touch calibration):
set them again afterwards. The web flasher keeps them unless you tick "Erase device". If a CYD
flash stops halfway, add `--baud 115200`.

Older esptool versions are called `esptool.py`. Check a download against `SHA256SUMS.txt`
from the same release. The `parts-*.zip` files hold the separate bootloader, partition
table and application images for tools that want them. Release images are built by the
project's CI with [`tools/release_bins.sh`](tools/release_bins.sh), which you can also run yourself.

### Arduino IDE

1. Install the **ESP32 board package** (Espressif) via the Boards Manager.

   > **Use a stable core (3.x).** PocketOBI is built and tested against the
   > **stable ESP32 core 3.x** (2.0.x also works). Avoid the **alpha/dev
   > releases** (e.g. `4.0.0-alpha1`): they build fine but flood the console
   > with harmless `-Wdeprecated-declarations` / `-Wmissing-field-initializers`
   > warnings coming from *the core itself* (`esp32-hal-ledc.c`, `Esp.cpp`, …),
   > not from PocketOBI. If you see those warnings, it is the alpha core, not a
   > bug here — select a 3.x version in the Boards Manager.

2. Install these libraries via the Library Manager:
   - Adafruit GFX Library
   - Adafruit ST7735 and ST7789 Library
   - RotaryEncoder (by Matthias Hertel)
   - (OneWire2 is bundled in this repo — nothing to install.)
3. Open `PocketOBI/PocketOBI.ino`.
4. Board: **ESP32C3 Dev Module**, USB CDC On Boot: **Enabled**.
5. Upload.

**CYD build (Arduino IDE):** also install **XPT2046_Touchscreen** (Paul Stoffregen,
v1.4), select **ESP32 Dev Module**, and put a `board_local.h` next to the sketch
containing `#define POCKETOBI_BOARD BOARD_CYD` (the file is gitignored).

**ES3C28P build (Arduino IDE):** no extra library (the touch driver is in the repo). Select
**ESP32S3 Dev Module**, USB CDC On Boot: **Enabled**, Flash Size: **16MB**, and put
`#define POCKETOBI_BOARD BOARD_ES3C28P` in `board_local.h` (add `#define ENABLE_VI 1` for Vietnamese).

> Note: Arduino requires the sketch to live in a folder named `PocketOBI`.
> If you downloaded a ZIP (GitHub adds a `-main` suffix), rename the inner
> sketch folder back to `PocketOBI` before opening it.

### PlatformIO (VS Code)

The `platformio.ini` at the repo root builds the **same sources** the Arduino IDE
uses, straight from the sketch folder — no separate project, no copy to keep in sync:

```bash
pio run -e esp32-c3             # build the ESP32-C3 product
pio run -e esp32-c3 -t upload   # build + flash
pio run -e cyd -t upload        # CYD alternative board
pio run -e es3c28p -t upload    # ES3C28P alternative board
pio run -e s3-st7796u -t upload # ESP32-S3-DevKitC-1 + ST7796U + GT911 touch
pio device monitor              # serial monitor (115200)
```

There is one env per board; always pass `-e`, otherwise `pio run -t upload` builds and
flashes every env in turn. The `esp32-c3` env uses `esp32-c3-devkitm-1` (works for the
ESP32-C3 SuperMini); change `board` in that env for a different ESP32-C3 module.

### Asia build

The Japanese, Korean, Vietnamese and Chinese screens are a separate image: `pio run -e esp32-c3-asia` (or
`cyd-asia`), or in the Arduino IDE put `#define ENABLE_CJK 1`, `#define ENABLE_EU 0` and `#define ENABLE_VI 1` in
`board_local.h`. Each Asian language can be left out on its own: for example `#define ENABLE_KO 0`,
`#define ENABLE_ZH 0` and `#define ENABLE_ZH_TW 0` give a smaller Japanese-only image (`ENABLE_JA` is the Japanese one).

## How it works

[<img src="docs/architecture.png" alt="PocketOBI architecture diagram" width="480">](docs/architecture.png)

From the battery up: the Makita pack speaks over a single data wire; the bundled
**OneWire2** driver (reused from OBI) handles the custom Makita bit timings; the
ESP32-C3 firmware is layered — protocol (frames + ENABLE, pack-type detection),
data decode (bytes → cells / temperature / errors / lock), display (Adafruit GFX
+ ST7789) and a small UI state machine — driving the TFT and, optionally, a USB
PC bridge.

### Temperature units

Temperatures are decoded as **1/10 K** (`T_C = raw / 10 - 273.15`), as the
[rosvall protocol docs](https://codeberg.org/rosvall/makita-lxt-protocol) and the obi-esp32 port do. The original Open
Battery Information app reads the same field as Celsius x100. No official Makita document states the unit, so treat
the absolute value as approximate; the difference between the two sensors is the dependable signal.

The BMS reports two sensors over the data line, "Sensor 1" and "Sensor 2" in the original protocol. PocketOBI labels
them **Cell/Board** in that order: that is our own observation, not a Makita document.

## Platform family

One standalone reader per battery platform, each in its own repo: same approach, its own protocol.

| Platform | Tag | Status |
|---|---|---|
| Makita LXT (18V) | ![LXT](https://img.shields.io/badge/-LXT-f4611c) | ✅ shipping — this repo |
| Makita XGT (40V) | ![XGT](https://img.shields.io/badge/-XGT-2563eb) | 🔜 planned |
| HiKOKI MultiVolt (BSL) | ![BSL](https://img.shields.io/badge/-BSL-16a34a) | ✅ shipping — [PocketOBI-BSL](https://github.com/TheRepairforge/PocketOBI-BSL) |

## Credits

- **Open Battery Information** by **Martin Jansson** — the original project that
  documents the Makita protocol and provides the OneWire2 library.
  https://github.com/mnh-jansson/open-battery-information (MIT)
- ESP32-C3 wiring reference: the `obi-esp32` port by appositeit.
- Root protocol reverse-engineering: the
  [rosvall/makita-lxt-protocol](https://codeberg.org/rosvall/makita-lxt-protocol)
  documentation (frame byte/nybble map, the three checksum ranges, per-type
  command sets) — the origin much of the LXT decoding traces back to.
- Unlock / frame-repair research: the
  [synrais/Makita-LXT-Battery-Monitor-Unlocker](https://github.com/synrais/Makita-LXT-Battery-Monitor-Unlocker)
  project, which documented the frame byte map, the CS0/CS2 checksums, the
  charger-lock nybble and the arm/write/store opcodes. That repository ships with
  **no license** (all rights reserved), so **none of its code is used here**;
  PocketOBI's unlock feature is a clean-room reimplementation from those
  (unprotectable) protocol facts only, cross-checked against real battery dumps.

## License

PocketOBI is licensed under the **PolyForm Noncommercial License 1.0.0** — free to
use, modify, and share for any **noncommercial** purpose (personal, hobby, repair,
education, research). Commercial use requires a separate license. See [LICENSE](LICENSE).

Bundled and reused third-party components keep their own licenses — see
[THIRD-PARTY.md](THIRD-PARTY.md). The bundled OneWire2 library and the upstream
Open Battery Information project remain under the MIT license.

---

<div align="center">

```
  ___         _       _    ___  ___ ___ 
 | _ \___  __| |_____| |_ / _ \| _ )_ _|
 |  _/ _ \/ _| / / -_)  _| (_) | _ \| | 
 |_| \___/\__|_\_\___|\__|\___/|___/___|
=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
       . No Guru Meditation required .
=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=-=
```

Built by **[The Repair Forge](https://www.youtube.com/channel/UCQL_-pcIEkrDPyljl3QPzcw)**

</div>
