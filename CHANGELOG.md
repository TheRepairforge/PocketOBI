# Changelog

All notable changes to the PocketOBI firmware are documented here.
Versioning follows [Semantic Versioning](https://semver.org/): MAJOR.MINOR.PATCH.

The version is defined in `pocketobi.h` as `FW_VERSION` and shown
on the boot splash and the About screen.

## [2.10.3] - 2026-12-23

### Changed
- **Packs that read as "LXT ?" now show their voltage class instead** (#43, #54, @yukonx). These are older
  packs that answer the main frame but return no text model and whose exact model cannot be read. PocketOBI
  already works out whether such a pack is a 4-cell 14.4 V pack or a 5-cell 18 V pack from the cells it reads,
  so it now says so: **"LXT 14.4V"** for a 14.4 V pack (like the BL1440) and **"LXT 18V"** for an 18 V one,
  rather than a bare "LXT ?". This is display only — it reads the pack exactly as before, adds no extra step,
  and does not claim the precise model (BL1440 vs BL1430…), which these packs do not report. Packs that give
  their model are unchanged, and a 14.4 V pack stays read-only as before.

- **"No response" only when the pack really did not answer.** The error screen used to say "No response" and
  ask to check the wiring whenever a read failed, even when the pack had answered. It now tells three cases
  apart:
  - the pack answered but part of a reading did not come back: "Read incomplete", "Pack answered, a read
    failed", then re-seat the pack and read it again;
  - the unlock refused the block it read back because bytes were missing (it writes nothing then, since
    2.9.2): "Read incomplete", "Nothing was written to the pack", then re-seat the pack and read it again from
    Repair;
  - the block read right before the unlock differs from the one Repair showed, with nothing missing (the pack
    changed in between): "Pack changed", "Nothing was written to the pack", then read it again from Repair.
  In every language; the new lines are our own translations outside English, corrections welcome.

### Fixed
- **A healthy pack could show "Temp reading off".** When the pack answered the live read only in part, a
  temperature that came back as 0xFF 0xFF was decoded as about 6280 °C, a thermistor fault on a pack with
  nothing wrong (and a missed answer read as 00 00, about -273 °C, did the same). A temperature outside
  -100..+250 °C is now treated as no read, as a cell voltage that came back as 0xFF already was: the screen
  says "Read incomplete" and asks to re-seat the pack and read it again. A sensor that is really dead (stuck
  inside that window) still shows as a fault. On the oldest packs (F0513), whose temperature is never used
  for the verdict, an unanswered temperature now shows "--" instead of a number, on the Debug screen too.
  A pack read cell by cell is asked again for a temperature it missed before the read counts as incomplete.

## [2.10.2] - 2026-12-18

### Added
- **Older packs that show "LXT ?" now show their model when it can be read safely** (#36). These packs answer
  the main frame but return no text model. PocketOBI now asks for the model the way these packs understand,
  then briefly drops the ENABLE line so the pack answers the next reads again: without that, the pack stays
  silent after the model question, which is what stopped these packs from reading on 2.10.0 (#54). Checked on
  a real BL1830 of this generation: its model, then every read, six times out of six. The model is taken
  only when it is an 18 V number (BL18xx). A pack that shows a charger lock or the error flag is not asked
  and stays "LXT ?", so nothing changes before an unlock or a Reset error. If a pack still does not read
  after the model question, PocketOBI waits 2 s, reads it again without asking, and does not ask that pack
  again until the next restart: that read then takes about 2 s longer once. Asking takes about one second
  on each read of these packs. Packs that already showed their model are not affected.

### Fixed
- **ESP32-S3 + ST7796U board: the single `.bin` image now starts when flashed at 0x0.** In 2.10.0 and 2.10.1
  that image put its bootloader at 0x1000, where an ESP32 expects it, while an ESP32-S3 starts from 0x0; the
  `OFFSETS.txt` in its `-parts.zip` gave the same 0x1000. Both now say 0x0.
- **Touch boards: calibrating with Flip screen on no longer leaves the touch inverted** (#55, @tweakertje).
  The calibration already measured the rotated screen and the flip was then applied a second time. The
  calibration is now stored for the unrotated panel, so it stays right when Flip screen is toggled later. If you calibrated with Flip screen on, run Calibrate
  once more after updating.

## [2.10.1] - 2026-12-15

### Fixed
- **Older F0513-generation packs read again** (#54). 2.10.0 added a model-read step (#36) that, on a pack which
  answers the main frame but returns no text model, issued an extra read to recover the model. On real
  F0513-generation packs that extra read stopped the pack from being read at all (reported on a BL1440 and a
  BL1820B; newer packs were unaffected). That step is removed: these packs read as before 2.10.0, shown as
  "LXT ?" without their exact model. Recovering the model safely is tracked again under #36.

## [2.10.0] - 2026-12-15

### Added
- **Bulgarian**, a full translation by @KoloTest (#46), in the standard build.
- **Touch boards, Settings > Calibrate:** the intro screen goes back to Settings by itself after 5 s with no
  tap, keeping the current calibration; a bar under OK shows the time left. A tap anywhere still starts the
  calibration, so the way out does not depend on where a badly calibrated tap lands (yukonx, #43).

### Changed
- **ESP32-S3-DevKitC-1 + ST7796U board (`s3-st7796u`):** DATA moves to GPIO2 and ENABLE to GPIO3. They were
  on GPIO45/46, strapping pins that the pull-ups held high at reset (GPIO45 high can select a 1.8 V flash
  supply). Rewire both lines when updating (yukonx, #43).
- **A pack with only the BMS error flag set now reads RESET ERROR, not UNLOCK** (#50). The verdict word
  names what the pack needs: UNLOCK when the charger lock is set, RESET ERROR when the lock is already gone
  and only the error flag is left (cleared with Tools > Reset error). Before, a pack that had just been
  unlocked could still read UNLOCK and look locked. The verdict colour and what each tool does are unchanged.
  The new word in Polish, Russian, Bulgarian and Vietnamese is ours, to be checked.
- Japanese: the thermistor action on the Repair screen is two characters shorter; it ran past the right
  edge of its card (#48).

### Removed
- Nine strings no screen showed any more, in every language (k-suzuki959, #48). Nothing on the screen changes.

### Fixed
- **Packs that do not answer the model read** (a BL1830 on #36): the model is now read a second way, the one
  the older F0513 packs use, and shown when it gives a BL18xx number; otherwise the pack still shows "LXT ?".
  Not tested on a real pack yet.

## [2.9.2] - 2026-12-10

### Fixed
- **Unlock: a block that came back incomplete is not written.** The unlock writes back the whole 32-byte
  block it read from the pack, with only the lock cleared. If the pack answered that read only in part
  (bytes coming back as 0xFF, as a weak contact can cause), the unlock would have written those bytes
  over the pack's own thresholds and cycle count. The block is now checked before the write: the pack's
  own check sums at the end of the block must match, it must not end in 0xFF 0xFF, and the read taken
  right before the write must be identical to the one the Repair screen showed. If any of this fails,
  nothing is written and the comm error screen is shown: re-seat the pack and try again. Every block we
  have from real packs passes.
- **Unlock: the hardware check runs again right before the write.** Unlock re-reads the pack just before
  writing (to make sure it is the same pack). That fresh read now goes through the same checks as the
  Repair screen: a hardware fault found on it (a pinned thermistor, a weak group, a dead sense wire) stops
  the unlock and goes back to Repair, where it was only checked on the first read before.
- **Cell voltages:** the decimal points of the five values line up again. A value ending in "1" sat
  further right, because the column was aligned on the ink of the last digit (k-suzuki959, #48).

### Changed
- Japanese: a native review of the strings ("ブロック" for a cell group, full sentences on the Repair
  lines, "充電回数から推定" under the Condition gauge) (k-suzuki959, #48).

## [2.9.1] - 2026-11-28

### Added
- **Touch boards, Settings > Calibrate:** an intro screen first (the three numbered targets, "Tap the target",
  an OK button); calibration starts only on a tap. It used to start at once (yukonx, #43).

### Changed
- Russian: the unlock result header reads "Итог разблокировки", kmklpd-maker's wording (#37).
- Russian: the pack is "Батарея" (feminine) throughout, with "АКБ" kept only where the full word does not fit,
  and every ending agrees with it: "ИСПРАВНА", "РАЗБЛОКИРОВАНА", "Выпущена"... (kmklpd-maker, #37). The toast
  shown when a different pack is found before a write reads "Батарея заменена".
- The caption under the Condition gauge ("est. from cycles") is now translated; it was English in every
  language (kmklpd-maker, #37).
- Russian: the card label "Verdict now" reads "Вердикт сейчас", and the verdict for a locked pack that an
  unlock should clear reads "НУЖНА РАЗБЛОКИРОВКА" (what the pack needs, not an order) (kmklpd-maker, #37).

### Fixed
- **Older packs that pulse their output after a read** (scp38, #41): ENABLE is no longer held low between
  operations. Once the bus has been quiet for 35 ms the line is released (the board pull-up holds it high),
  and before the next command it goes low for 25 ms, then high as before. The release no longer waits for the
  screen to be drawn, which kept the line low for about 220 ms after a read. The gaps inside one operation and
  the 100 ms bus power-cycle after Reset error are unchanged; during an unlock the line stays low from the
  write's store through the power-cycle that commits it, as before. At power-on the line is released during
  the splash instead of staying low for 1.5 s. Over the PC bridge each command from the PC is its own
  transaction: the line stays low through the gap to the next one, as before, for up to 120 ms (above the
  100 ms power-cycle a written frame needs to commit), and is released if the PC goes quiet longer.
- **Older packs with the F0513-family cell readout (hybrid generation):** a charger-locked pack no longer
  says "Our unlock should hold" on the Battery and Repair screens. The unlock has not been taken by this
  generation on any pack seen so far, so those screens now show the same caveat as the confirm step
  ("F0513 chip: unlock may not hold."), in yellow. The unlock stays available (PackScope #2).
- **Touch boards, Settings:** a tap in the empty space under the list does nothing. It used to count as a tap
  on the last row and start Calibrate, which the larger 480x320 screen made easy to hit (yukonx, #43).
- **Old packs read over the F0513 command set** (#36): a cell that reads under 0.5 V is read again before it
  counts. A pack that misses one answer no longer gets a "resolder sense wire" verdict from a single bad read;
  a cell that reads 0 V every time keeps its fault verdict, and the finding now names that group instead
  of the lowest group above 0.1 V.
- Russian, launcher: when the pack voltage and the verdict do not fit the Battery tile together, the tile
  shows the verdict alone ("НУЖНА РАЗБЛОКИРОВКА" ran past the tile border on 320x240 screens).
- **Identified 18 V packs with a high fifth cell reading** (#43 follow-up): the 14.4 V detection for a pack
  with no model string no longer applies to a pack whose model is known. An 18 V pack with a sense-tap
  fault on group 5 is again refused as a failed read, instead of being shown as a healthy 4-cell pack.
- Diagnosis card: the reason line is copied with a length limit, so a longer translation can never
  overwrite the fault fields next to it.

## [2.9.0] - 2026-11-19

Russian, Korean/Japanese/Chinese on the ILI9341 CYD, old 14.4 V packs, and a contributed 3.5" board.

### Added
- **Asia build for the ILI9341 CYD** (backlog #85, discussion #44): new release download
  `cyd-ili9341-asia`, the `cyd-asia` languages (EN/JA/KO/VI/ZH/TW) with the ILI9341 panel orientation.
  Until now an ILI9341 CYD could only run the standard languages. Tested on one tester's panel.
- **Russian** (requested in #37), in the standard build after Polish: every screen, in Cyrillic. The Russian alphabet
  is drawn by the same narrow text path as the accents: letters that look like Latin ones reuse
  the screen font's own letter, the others are full glyphs per screen font
  ([docs/NARROW_GLYPHS.md](docs/NARROW_GLYPHS.md)). **Provisional:** a draft by kmklpd-maker
  (thanks!) over our machine translation; **review by a native speaker wanted** on #37.
- **ESP32-S3-DevKitC-1 + ST7796U + GT911 board** (`BOARD_S3_ST7796U`, envs `s3-st7796u` and
  `s3-st7796u-asia`), contributed by yukonx (#43): a 3.5" 320x480 SPI panel used in landscape, touch
  only, the UI uses the whole 480x320. Header-only GT911 driver (`touch_gt911.h`, `TOUCH_GT911`), ST7796
  start-up sequence (`st7796PanelInit()`). Wiring and the module's resistor mod: README, alternative
  boards. Tested on the contributor's board only; not in the release downloads.
- A board can now have a panel bigger than 320x240: `SCREEN_W` / `SCREEN_H` (ui_theme.h) default to
  320x240 and a board overrides them; `PANEL_W` / `PANEL_H` select a panel class that skips the ST7789
  offset maths (`narrow_render.h`). The touch map and the calibration / test screens follow the size.
- `TFT_BL_ON`: backlight level per board (default HIGH, unchanged for every existing board).
- hostsim: `--board st7796u`, with a fake GT911 on a `Wire` shim.

### Fixed
- **Old 14.4 V packs that do not report their model** (BL1440, #43): read as 4 cells, read-only,
  instead of 5 cells with an impossible fifth reading that made the whole read fail. The two CLEARs
  sent before this cell read now go only to a pack identified as F0513. Idea and capture by yukonx.
- A KPI card label had room for 23 ASCII characters only; a two-byte script (Russian) needs 40 bytes.
- Traditional Chinese: stray space removed from a wiring-help step.
- OneWire on an ESP32-S3: the direct-GPIO code treated GPIO 34+ as input-only and ignored GPIO 46+
  (plain-ESP32 limits), so a 1-Wire pin such as 45 never drove the bus. The S3's GPIO 0..48 are all
  bidirectional now (a change to the bundled copy of Paul Stoffregen's OneWire library). Other targets
  are unchanged.

## [2.8.0] - 2026-11-12

Real accents on the screen, and Polish.

### Added
- **Accented letters.** French, German and Spanish are shown with their accents ("Réglages",
  "Brücke", "Batería") instead of ASCII spellings, and Vietnamese with its diacritics. An accented
  letter is the screen font's own letter plus small marks, so text keeps its width
  ([docs/NARROW_GLYPHS.md](docs/NARROW_GLYPHS.md)). Latin-1 and Latin Extended-A are covered, so
  a new Latin-script translation needs no font work. Spanish gets its opening "¿" and "¡".
- **Polish** (requested in #39), in the standard build after Spanish: every screen, with its
  diacritics. **Review by a native speaker wanted**: send corrections on #39.
- The Vietnamese diacritics were restored from the original ASCII translation: **review by a native
  speaker wanted.**

### Changed
- Fault rows draw their title one pixel lower, so a stacked accent over a capital clears the card edge.

## [2.7.2] - 2026-11-12

Two screens that said more than they knew.

### Changed
- **Repair, a pack with only a stored error code.** When the BMS has an error code recorded but no
  charger lock, the verdict says UNLOCK (the error can be cleared) but Repair answered "Nothing to
  repair". It now points to the tool that clears it: "Use Tools > Reset error".
- **Tools > Reset error on an older (F0513) pack** is no longer offered: this generation's error
  register is not read, so the result screen could only say "no error" without knowing it. It now
  shows NOT SUPPORTED, and nothing is written.
- The Repair card of such a pack says the same ("Reset error", "Use Tools > Reset error") instead of
  "False lockout, our unlock should hold"; the pointer is not shown on a 14.4 V pack or without a valid
  reading.

### Fixed
- **A pack swapped on a confirm screen.** Unlock and Reset error now re-read the pack right before
  writing and compare its ID with the one read before: the unlock builds its write from the earlier
  reading, so a pack changed in between could have been written with another pack's data. On a
  different pack nothing is written, a "Pack changed" message shows, and Battery shows the new pack.
- **PC bridge version.** The bridge reported 2.5.2 to PackScope since 2.5.2; it now reports the
  firmware's own version. Display only: PackScope checks the protocol version, which is unchanged.

## [2.7.1] - 2026-11-03

A native-speaker review of the Japanese, and finer readings.

### Changed
- **Japanese wording reviewed by a native speaker**: more natural, more precise labels (for
  example 製造番号 for the serial number, 定格容量 for the rated capacity, 製造日 / 組立日 for the
  dates, タッチ in the touch hints), and the temperature shown with ℃. Thanks to k-suzuki959 for
  the review ([pull request #35](https://github.com/TheRepairforge/PocketOBI/pull/35)).
- **Finer readings**: cell voltages to 3 decimals (cell bars, Health, Debug), pack voltage to 2
  decimals on the home tile, temperatures to 0.1 degree.
- Japanese shows the charge count as label then number (充電回数 127).

### Added
- **One build switch per Asian language** (`ENABLE_JA`, `ENABLE_KO`, `ENABLE_ZH`, `ENABLE_ZH_TW`):
  leave a language out for a smaller image. The Asia images still carry them all.

## [2.7.0] - 2026-11-02

Traditional Chinese in the Asia build.

### Added
- **Traditional Chinese** in the Asia build (Settings > Language > TW), Taiwan character forms,
  translated by a Taiwanese user (#38). The "Connecting..." wording (連接中...) is ours, provisional.

## [2.6.0] - 2026-10-27

A third board, the ES3C28P (ESP32-S3 with capacitive touch), and Simplified Chinese in the Asia build.

### Added
- **ES3C28P board** (LCDWiki, 2.8" ESP32-S3, ILI9341V panel, FT6336G capacitive touch). Same
  screens and logic as the CYD, driven by touch, with Settings > Calibrate. Languages EN / FR /
  DE / ES / VI. The pack lead takes two of the board's sockets (DATA and ENABLE from Expand,
  3.3 V and GND from I2C), with 470 Ω pull-ups: see the README. New release image
  `PocketOBI-vX.Y.Z-es3c28p.bin`. Thanks to the community tester of
  [discussion #22](https://github.com/TheRepairforge/PocketOBI/discussions/22), who brought the
  board up and tested every early build.
- **Simplified Chinese** in the Asia build (Settings > Language > ZH), translated by a Chinese
  user ([issue #29](https://github.com/TheRepairforge/PocketOBI/issues/29)). Thanks to
  wu3266089-collab for the translation! The
  "Connecting..." banner, added after the translation, has our own provisional wording:
  corrections welcome.

## [2.5.2] - 2026-10-25

The screen no longer looks frozen while a pack is read, and the short messages are easier to read.

### Added
- **"Connecting..." while the pack is read** (pull request
  [#33](https://github.com/TheRepairforge/PocketOBI/pull/33)). Opening Battery or Repair,
  refreshing the battery page, and the Tools error-reset and debug reads now show a yellow
  "Connecting..." banner until the pack has answered; an error reset shows it while it writes.
  In every language of both builds. Thanks to scp38 for the contribution.

### Changed
- **Short messages** ("LEDs ON", "Nothing to repair", "Fix hardware first", ...) are drawn in
  the same font as the rest of the interface instead of the enlarged pixel font.

### Build
- Release images are built by the project's CI with `tools/release_bins.sh`, which you can
  also run yourself. The PlatformIO platform is pinned to `espressif32@7.1.3` (Arduino core
  2.0.17), the one every release was built on.

## [2.5.1] - 2026-10-22

An honesty fix on the Repair wizard for the oldest Makita BMS generation, and read-only support
for 14.4 V LXT packs.

### Added
- **14.4 V LXT packs (BL14xx), read-only** (issue #28). These 4-cell packs fit the same
  connector and answer like an 18 V pack, but report a fifth cell at 0 V, so a healthy pack used
  to read as a broken sense wire and a red "hardware fix". A pack whose model starts with
  `BL14` is now read as 4 cells: four cell bars, "LXT 14.4V" as the type, the verdict and the
  checks on four cells. Unlock and error reset are not offered on these packs (not validated);
  a charger lock shows as LOCKED with "not supported". A pack whose model is not readable is
  still treated as 5 cells.

### Changed
- **Unlock confirm, older (F0513) packs.** On a pack read through the F0513 cell path, the
  unlock confirm screen now shows a yellow caveat — the unlock is not validated on this
  generation and the pack may read still locked — in place of the generic scope line. The
  button stays available (you can still try); a newer pack is unchanged. This follows bench
  evidence that the frame write does nothing on an F0513-generation BMS, so the screen no
  longer implies the write will take. Mirrored in the PackScope companion app.

## [2.5.0] - 2026-10-19

A redesigned interface on every screen, Korean and Vietnamese in a new Asia build, safer touch confirms on the
CYD, and honest results when a read goes wrong. (There is no 2.4.0 release: its work ships here.)

### Added
- **Korean.** A first-draft Korean translation of every screen (not reviewed by a native
  speaker yet: corrections welcome, see `docs/TRANSLATING.md`).
- **Vietnamese**, translated by a Vietnamese user (thank you!), without accents since the
  device fonts have none.

### Changed
- **The Japanese build becomes the Asia build:** EN + Japanese + Korean + Vietnamese, selectable in Settings >
  Language. French, German and Spanish stay in the standard build. The release files are now
  `-esp32-c3-asia.bin` / `-cyd-asia.bin` (they were `-ja`). A language saved on the device that a
  build does not offer falls back to English.
- **New interface on every screen**, built from one shared set of components (status card,
  KPI tiles, check rows, before/after cards, list rows). Every screen has a footer that says
  what the controls do, headers are in sentence case, and results use a clear status word
  (UNLOCKED, STILL LOCKED, CLEARED, UNCHANGED, NOT RE-READ, NO RESPONSE...) with a one-line
  explanation under it.
- **Battery pages:** the pack status and the PACK / TEMP tiles sit above the cell group; the
  five cell voltages show 2 decimals in a lighter font, the spread keeps 3. Without a pack the
  pages keep their layout and show `--` instead of the last pack's values.
- **Repair:** the diagnosis lists what was checked, the confirm screen says what the write will
  do and names its buttons (Cancel / Unlock), a progress card follows the four unlock steps, and
  the result shows the state before and after plus the verdict on the re-read.
- **Tools** now has two pages (device tools, then the pack actions marked WRITE); **Settings**,
  **Comm error** (a list of three checks to try), **PC bridge**, **Debug**, **About** and the
  **splash** follow the same design.
- Changing a page in Tools or moving the selection no longer redraws the whole screen (no flash).

### Fixed
- **CYD: a tap anywhere on "Unlock pack?" or "Reset error?" ran the write.** Only the primary
  button confirms now; Cancel cancels and a tap elsewhere does nothing. The CYD footers now say
  what a tap does instead of naming encoder moves.
- **A corrupted read is no longer shown as a battery fault**
  ([#16](https://github.com/TheRepairforge/PocketOBI/issues/16)): a cell above 5 V or a pack
  above 22 V is a bad read (usually wiring or pull-ups), reported as a comm error instead of a
  HARDWARE FIX verdict that blamed the pack.
- **Reset error result:** when the re-read after the reset failed, the screen said UNCHANGED (a
  false "real fault" diagnosis). It now says NOT RE-READ, with no verdict.
- An older (F0513) pack read after a standard pack showed the previous pack's assembly date.
- With no pack connected, the read gives up sooner (the live read is skipped when the pack did
  not answer the first one).

### Known issue
- **Flashing a merged `.bin` by hand at `0x0` resets the saved settings** (language, screen
  flip, touch calibration on the CYD): the image covers the settings area. The web flasher keeps
  them unless you tick "Erase device". Set them again after a manual flash.
- Japanese: long text wraps on character boundaries and is never cut mid-character.

### Docs
- README, TROUBLESHOOTING and the CYD guide describe the new screens.
- `HARDWARE.md`: the J3 pin map matched the schematic, not the fabricated board (pad 1 = ENABLE,
  pad 5 = DATA); the hardware README now gives 470 ohm for R1/R2.
- `TRANSLATING.md` covers Korean and Vietnamese; the translation issue form accepts them.

### For contributors
- Screen-demo builds `esp32-c3-demo` / `cyd-demo` show every screen with fictional packs, so
  the interface can be reviewed on a panel without packs in each state. Not a shipping firmware:
  they never read or write a pack.
- 43 strings no screen uses any more were removed from the translation table; translators
  only see what is on screen.
- `tools/gen_cjk_glyphs.py` takes `--lang ja|ko` and an optional `--tree` (another firmware tree),
  and `--check` also tells whether the glyph table is current, without the fonts.
- `tools/hostsim/hostsim.py --asia` replaces `--ja`.

## [2.3.1] - 2026-10-08

### Fixed
- **CYD fitted with an ILI9341 panel** (some dual-USB boards, issue
  [#18](https://github.com/TheRepairforge/PocketOBI/issues/18)): the image was mirrored and
  red/blue swapped, because the ST7789 orientation was written to it. New build option
  `CYD_ILI9341` (in `board_local.h`, or the `cyd-ili9341` PlatformIO env) writes the ILI9341
  orientation instead; the release carries a ready `cyd-ili9341` binary. The plain CYD build is
  unchanged. After flashing, run Settings > Calibrate touch once. Thanks to stampeder for the
  reports and the test.
- Two harmless compiler warnings in `OneWire2.cpp` (`#undef` with trailing tokens).

## [2.3.0] - 2026-10-08

Japanese on every screen, a new logo, and the first release with ready-to-flash binaries.

### Added
- **Japanese build** (`ENABLE_CJK=1`; PlatformIO envs `esp32-c3-ja` and `cyd-ja`). Every
  screen is translated except Debug, PC Bridge and About, which stay in English. The text
  is a **first draft no native speaker has reviewed**: corrections are very welcome, see
  `docs/TRANSLATING.md`. Glyphs come from Noto Sans JP Medium (16 px) and Fusion Pixel
  12px ja (12 px), both under the SIL Open Font License (`THIRD-PARTY.md`).
- **The CYD touch-calibration screen is translated** (FR/DE/ES/JA).
- **Screen simulator, `tools/hostsim`**: compiles the real firmware for a PC and saves every
  screen as an image, per language and board, so a translation can be checked without a board.
- **Prebuilt binaries on every release**: one merged image per board (and per language
  build), plus the separate parts and a `SHA256SUMS.txt`. See README, Build & flash.
- **Translation issue form** and a translator guide (`docs/TRANSLATING.md`) covering German,
  Spanish and Japanese.

### Changed (internal, no behaviour change)
- **Firmware source split into modules.** The single `PocketOBI.ino` (~2.6k lines)
  is now a thin sketch (`setup`/`loop` + globals) plus a shared `pocketobi.h` and
  `protocol` / `unlock` / `decode` / `display` / `ui_nav` / `bridge` `.h`/`.cpp`
  modules. Both toolchains build the same root tree unchanged; the flashed firmware
  is functionally identical (same RAM, same behaviour). Pure restructure for
  readability and to give the next protocol family a clean seam.

### Changed
- **New PocketOBI logo** on the splash and About screens: a battery outline split by a
  pulse line, in the Repair Forge orange (replaces the battery-and-bolt mark).

## [2.2.0] - 2026-10-01

Adds a second, alternative carrier board, the **CYD**, with a touch UI. The
ESP32-C3 product is unchanged.

### Added
- **Second carrier board: the CYD (ESP32-2432S028R)** — a development /
  alternative target alongside the shipping ESP32-C3. Same firmware logic,
  different pins and input device, selected at build time. The per-board pin
  map and the board selection live in `board_config.h`.
- **Resistive-touch UI (XPT2046) on the CYD.** The 2×2 launcher, menus and the
  paged Battery view are tap-navigable, with on-device touch calibration
  (Settings > Calibrate) stored in NVS.

### Changed
- **Deterministic multi-board builds.** Each PlatformIO env pins its board with
  `-D POCKETOBI_BOARD`, and the optional (gitignored) local override file is only
  consulted when no board was set explicitly — a build always produces the board
  its env names. The board-selection `#if/#elif` chain lives in `board_config.h`
  (a real header) so the PlatformIO `.ino`→`.cpp` step cannot mangle it.

### Fixed
- Includes the 2.1.1 fix (false "suspect hardware" verdict on healthy BL1850B
  packs), rolled forward from the 2.1 line.

### Note
- The CYD is an alternative board, **bench-validated end to end** (touch UI and
  pack read over the CN1 connector). The ESP32-C3 remains the reference product.
  Wiring and build notes: README (Alternative board: CYD) and `CYD_NOTES.md`.

## [2.1.1] - 2026-09-18

### Fixed
- **False "suspect hardware" verdict on healthy BL1850B packs.** The on-device Debug
  screen showed "Latched: YES" and the verdict read SUSPECT on packs that are balanced,
  unlocked and working, because the low-level BMS marker it relied on turned out
  to be a constant these packs always carry, not a stored fault. The marker no longer
  affects the verdict; a genuinely locked pack is still detected by its charger lock. The
  Debug screen now shows the raw marker bytes for reference. (Reported via issue #13.)

## [2.1.0] - 2026-08-28

First public release since 1.0.0 — the **V2 interface** on a **single-source build**.
(The `2.0.0` line was developed but never published; its work ships here as part of `2.1.0`.)

### Added
- **New V2 interface.** A 2×2 launcher (Battery / Repair / Tools / About), encoder-driven,
  that jumps straight to the Battery view when a pack is connected.
- **Paged Battery view** (turn the encoder): Overview / Health / Identity.
  - *Overview* — per-cell voltage bars (green / yellow / red), pack voltage, cell spread.
  - *Health* — our own cycle-based Condition estimate, over-discharge / over-load wear
    counters, cell min/max + spread, and both temperature sensors + spread.
  - *Identity* — model, charge count, manufacturing date, capacity, and the pack
    **serial number** (ROM ID in Makita 16-char hex format).
- **Traffic-light verdict** — HEALTHY / REPAIRABLE / REAL FAULT, plus an orange
  "possible HW fix" tier — shown on the Battery tile and screens.
- **Repair wizard** — a staged, feasibility-first decision tree: comms check →
  hardware faults (broken sense wire / weak group / imbalance / thermistor, each naming
  the group or sensor) → lock + prognosis (false lockout "should hold" vs a memorised
  fault "unlikely to hold"). A hardware fault blocks the unlock.
- **Multilingual UI** — English, French, German, Spanish.
- **Desk compatibility contract** (PC-bridge opcode `0x02`) reporting a protocol version,
  battery-family id and cell count, so PocketOBI Desk routes to the right decoder and shows
  a non-blocking warning on a version mismatch. The bridge transport stays a stable drop-in
  ArduinoOBI regardless of version.

### Changed
- **Single-source build — the PlatformIO mirror is gone.** A root `platformio.ini`
  (`src_dir = .`) now builds the same files the Arduino IDE compiles, straight from the
  sketch folder; the old `platformio/` mirror project and its `sync.ps1` / `sync.sh` are
  removed. `PocketOBI.ino` stays at the repo root, so the Arduino IDE build is unchanged —
  one set of sources, both toolchains, nothing to keep in sync.
- **Thermistor finding is now evidence-based**, an observation plus a suggested re-check
  rather than a bare "replace the sensor"; a sensor-spread divergence is a soft "possible
  HW fix" that does **not** block the unlock.
- **One verdict everywhere.** The Repair wizard banner shows the exact same verdict —
  word, colour and icon — as the Battery tile, computed from a single source.
- **The undecoded raw "status" byte no longer drives any decision.** The error-reset
  result now tracks the real BMS fault register (LOCKED → OK = "cleared", still LOCKED =
  "unchanged", nothing set = "no error to clear"); the raw byte is shown only on the Debug
  screen, marked undecoded.
- **Repair prognosis reads as guidance, not a guarantee** — a memorised-fault marker is a
  hint ("unlikely to hold"), never a hard verdict, and never blocks an unlock attempt.

### Fixed
- **PC bridge hardening** — serial buffers are bounded against oversized `len` / `rsp_len`,
  and truncated frames are dropped instead of half-executed (the PC app simply resends).
- **Removed the dead V1 menu/screen cluster** (~225 lines) left unreachable under V2
  navigation.
- **PC-bridge interface version derives from the firmware version** (was hardcoded/stale).

### Notes
- The public version jumps **`v1.0.0 → v2.1.0`**; `2.0.0` was internal-only.
- Licence: PolyForm Noncommercial 1.0.0 (unchanged from 1.0.0). Upstream Open Battery
  Information and the bundled OneWire2 remain MIT — see `THIRD-PARTY.md`.

## [1.0.0] - 2026-08-05

First official, stable release. The core decodes (protocol, temperature, cell
voltages, capacity, charge count) are cross-validated on real packs. A larger V2
(more readouts + UI overhaul) is planned separately.

### Changed
- **Faulty-thermistor reading now flagged explicitly.** When a temperature sensor
  reads outside the plausible window it is shown with a leading `!` in red on the
  home chip (e.g. `!-30/31`) = suspected **faulty sensor / hardware fault**, not a
  real extreme temperature. (A dead thermistor pins near -30 C.)

### Validated
- **Temperature unit (1/10 K) validated on real packs.** Readings from several packs
  (including one with a known faulty thermistor) confirm `T_C = raw/10 - 273.15`, and
  that a dead thermistor reads a pinned absurd value (~ -30 C) — exactly the behaviour
  PocketOBI already flags. No decode change needed; the comments now record it.

## [0.9.7] - 2026-08-04

### Added
- **Details screen: state-of-health estimate + protection thresholds.** The
  standard-battery Details view now shows `Health~` (a cycle-based SoH *estimate*,
  the `~` marking it as an estimate rather than the BMS's own gauge) and
  `Prot OL/OD` (over-current / over-discharge protection thresholds, in %). All
  three are decoded from the ROM message frame already read — **no extra bus
  traffic**. The decodes are corroborated by both sides of the
  [m5din-makita](https://github.com/no-body-in-particular/m5din-makita) fork (its
  reader and its BMS emulator store/read the same bytes the same way). Values are
  best-effort: the absolute figures are not yet confirmed against a bench meter.
- **Dual capacity-format decode.** Battery capacity (frame byte 16) is now decoded
  for both encodings: newer packs store it directly in whole Ah, older packs store
  a nibble-swapped value in tenths of an Ah. (From the MIT-licensed
  [drakosha/makita-battery-tools](https://github.com/drakosha/makita-battery-tools).)

### Documented
- **Secondary frame checksums (CS3/CS4 in byte 31).** Added an in-code note on the
  two secondary checksums (byte 31: covers bytes 22-23 and 24-30, the latter
  including overload / over-discharge / cycle-count). No behaviour change - the
  unlock only touches the CS2 range - but any future write to bytes 22-30 must
  recompute byte 31. Corroborated by drakosha/makita-battery-tools, whose decode of
  the three primary checksums matches ours exactly.

### Changed
- Temperature-unit note (README + code comment) upgraded from "disputed" to
  "well-supported": the 1/10 K decode is now corroborated by four independent
  sources (rosvall, obi-esp32, and both the reader and BMS emulator of the
  m5din-makita fork). Open Battery Information's Celsius×100 is the outlier.

## [0.9.6] - 2026-08-02

### Added
- **PlatformIO build** (`platformio/`): a conventional PlatformIO project
  (src/ + lib/) for VS Code users, alongside the Arduino IDE build. It mirrors
  the root Arduino sources via `platformio/sync.ps1` / `sync.sh`; the root
  `PocketOBI.ino` remains the single source of truth. (Addresses issue #1.)

## [0.9.5] - 2026-08-02

### Changed
- The home temperature chip now shows **both sensors** (cell / MOSFET, e.g.
  `28/31`) instead of only the cell reading, so a disagreement between the two is
  visible at a glance. It turns red when either reading is outside the plausible
  window (likely faulty thermistor). F0513 (single sensor) is unchanged.
- README/HARDWARE wording tidied for the public release; the unlock/repair is
  described by its scope (clears a false charger lockout on an otherwise-healthy
  pack; never overrides the BMS's own fault protection).

## [0.9.4] - 2026-07-30

### Fixed / hardened (pre-release audit against all protocol sources)
- **PC bridge** now reports the real firmware version in the interface-version
  query (was hardcoded to 0.8.x).
- **F0513**: clear `romId`/`msg` on the F0513 path so Debug/raw no longer shows
  stale data left over from a previously-read standard pack.
- **10-cell / 36V packs (BL36xx)**: detected (battery type >= 30) and shown as
  "not supported (18V only)" instead of a misleading 5-cell dashboard.
- **Robustness**: guard against a `uint8_t` underflow if a `0x33` command were
  ever defined with `rsp_len < 8`.
- Added a note that the **F0513 temperature unit is unverified** (kept at /100;
  the standard path uses 1/10 K).

## [0.9.3] - 2026-07-30

### Added
- Implausible-temperature flag: when the cell temperature falls outside a
  plausible window (`TEMP_MIN_PLAUS`..`TEMP_MAX_PLAUS`, -20..80 C), the home
  temperature chip turns red and shows a trailing `?` (e.g. `T -30?`) — a
  likely faulty thermistor. It is a suspicion, not a confirmed diagnosis.

## [0.9.2] - 2026-07-30

### Fixed
- **Temperature decoding**: the protocol reports temperature in **1/10 K**
  (`raw = (T_C + 273.15) * 10`), not Celsius x100. Cell and MOSFET temperatures
  are now decoded as `raw / 10 - 273.15`. Previous values were a few degrees off
  on a healthy pack, and — more importantly — a **faulty thermistor** (which
  reports an absurd value the charger rejects as a "temperature" fault) now shows
  its true reading (e.g. ~ -30 C) instead of a misleading normal-looking number.

## [0.9.1] - 2026-07-29

### Added
- Serial trace of the raw frame write/store (`ow33`) under `COMM_DEBUG`, so the
  otherwise-invisible unlock writes show up in the logs.

### Fixed
- Home + Details **LOCKED/UNLOCKED** now reflects the real **charger lock**
  (nybble 34 / CS0 / CS2 mismatch, i.e. what actually makes the charger refuse a
  pack), not only the failure code (nybble 40). Details also shows a `ChgLock:`
  line listing the causes (`N34`/`CS0`/`CS1`/`CS2`). Previously a frame whose
  charger-lock nybble was set could still read UNLOCKED on screen.

## [0.9.0] - 2026-07-26

### Added
- **Unlock / repair** menu entry: rewrites a battery frame to make the charger
  accept a pack whose cells are healthy but whose stored frame trips the charger
  lock. Clears the charger-lock nybble (nybble 34) and recomputes all three
  frame checksums (CS0, CS1, CS2 - CS0/CS2 gate the charger, CS1 the battery's
  internal lock), then writes the frame back
  (arm `CC F0 00` -> write `33 0F 00` + 32 bytes -> store `33 55 A5`), power-
  cycles the bus and clears the internal error register. Guarded by a
  confirmation screen; if the frame is already valid, no write is performed.
  Shows the lock causes before -> after. Manufacturing/status bytes (incl.
  byte 19 / `0xA5`) and the failure code (nybble 40) are never modified.
- Result screen reporting the remaining lock causes (`CS0`/`CS1`/`CS2`/`N34`) and
  an Unlocked / Still-locked verdict.

### Changed
- **Error reset** now runs the full sequence: enter test mode -> `DA 04` ->
  exit test mode (`CC D9 FF FF`) -> bus power-cycle, so the BMS actually commits
  the internal error-register clear (previously it stopped after `DA 04`).

### Notes / credit
- The unlock/frame-repair capability is a **clean-room** reimplementation from
  publicly documented protocol facts (frame byte/nybble map, checksum ranges +
  formula, nybble-34 charger lock, arm/write/store opcodes). Sources:
  - **rosvall/makita-lxt-protocol** (Codeberg) — root reverse-engineering of the
    frame layout and the three checksum ranges (0-15, 16-31, 32-40).
  - **synrais/Makita-LXT-Battery-Monitor-Unlocker** — frame-repair method and the
    empirical charger-validation results (only nybble 34, CS0, CS2 gate the
    charger). This repo ships with **no license** (all rights reserved), so none
    of its source code is used — only the unprotectable protocol facts, cross-
    checked against real battery dumps.
  - Base protocol credit remains Open Battery Information (Martin Jansson, MIT).

## [0.8.1] - 2026-07-21

### Changed
- Clearer lock status: home footer shows **UNLOCKED** (green) / **LOCKED** (red)
  instead of "OK". Added an explicit colored "State: UNLOCKED/LOCKED" line to the
  Details screen.

## [0.8.0] - 2026-07-21

### Added
- **PC bridge mode** (menu entry "PC bridge"): the device acts as a USB <->
  OneWire bridge, a drop-in replacement for the ArduinoOBI, so the desktop
  **Open Battery Information** app talks to PocketOBI directly (select the
  Arduino OBI interface + PocketOBI's COM port). Handles the version query and
  the 0xCC / 0x33 / F0513 (0x31,0x32) commands via the existing sendCommand().
  Back button exits. Dual use: standalone tester AND PC adapter.

### Changed
- COMM_DEBUG serial tracing defaults to OFF (comms validated). It MUST stay off
  in PC bridge mode or it would corrupt the binary protocol.

## [0.7.0] - 2026-07-21

### Added
- Estimated state of charge (SoC ~%) on the home screen, derived from the
  average cell voltage (piecewise-linear Li-ion OCV curve; approximate, shown
  with a "~").

### Changed
- Boot now goes: splash (~1.5 s) -> menu directly. No auto-read and no
  "no battery" home screen; the user picks what to do from the menu.

## [0.6.2] - 2026-07-21

### Changed
- Removed the auto-read at boot. The boot splash now shows for ~1.5 s as a
  simple logo screen, then the home screen appears; the user starts a read from
  the menu. (First real-hardware validation: reads a BL1860B correctly.)

## [0.6.1] - 2026-07-21

### Changed
- Ground is now taken from the main B- terminal (simpler and more reliable than
  signal pin 5; same ground). Wiring docs updated accordingly.
- "beta" tag shown on the splash and About screens; README gains a "Step 1
  (beta)" status section and a link to The Repair Forge YouTube channel.

## [0.6.0] - 2026-07-21

### Changed
- Tool named **PocketOBI** (standalone OBI client). Boot splash now shows the
  name in big two-tone letters ("Pocket" teal + "OBI" orange) instead of the
  logo. About screen features PocketOBI, credits "The Repair Forge" as creator,
  and keeps the base-project credit (Open Battery Information, Martin Jansson).

### Removed
- Primitive-drawn logo mark (anvil/wrench/spark) dropped in favor of the name.

## [0.5.0] - 2026-07-21

### Added
- Credit to the base project on the About screen: Open Battery Information by
  Martin Jansson (MIT), github.com/mnh-jansson.

## [0.4.0] - 2026-07-21

### Added
- Boot splash screen (title + version + "Reading battery...").
- Auto-read on startup: the tool attempts a battery read at boot, so the home
  screen shows real data immediately when a pack is present instead of always
  claiming "no battery" before ever checking.

### Changed
- Home "no battery" screen now only appears after an actual read attempt, with
  a clearer prompt ("Connect a pack, then Menu > Read battery").

## [0.3.2] - 2026-07-21

### Fixed
- Battery communication never started: the code aborted every transaction on
  `makita.reset()` returning 0. The Makita BMS does not assert a standard
  OneWire presence pulse, so the official ArduinoOBI ignores that return value.
  We now reset and talk regardless, and detect "no battery" from an all-0xFF
  response instead.

### Added
- COMM_DEBUG serial trace of every OneWire transaction (presence flag, ROM ID,
  received bytes) to diagnose battery communication on real hardware.

## [0.3.1] - 2026-07-21

### Fixed
- Encoder rotation direction was reversed; swapped A/B in the RotaryEncoder
  constructor so turning right moves down the menu.

## [0.3.0] - 2026-07-21

### Added
- Secondary "back" button support on the module's KO button (wire KO to GPIO2):
  short press = go one screen back (sub-screen -> menu, menu -> home),
  long press (>= 600 ms) = jump straight to home. Uses the internal pull-up,
  so it stays inert until KO is actually wired.

## [0.2.0] - 2026-07-20

### Changed
- Menu bullets replaced with real icons drawn from primitives (battery, list,
  refresh, sun, sun-off, code, info). On the highlighted row the icon is forced
  to the light header color so it stays visible on the accent background.

## [0.1.0] - 2026-07-20

First versioned release. The firmware is feature-complete on the UI side but
the battery OneWire2 communication has not yet been validated against real
hardware (waiting for the battery connector).

### Added
- Standalone Makita LXT reader on ESP32-C3 + ST7789 2.4" TFT + EC11 encoder.
- OneWire2 protocol layer (bundled), commands ported from `makita_lxt.py`.
- Automatic standard / F0513 battery detection.
- Home screen with per-cell voltage bars, color-coded anomalies
  (green / yellow / red) and status chips (temperature, spread, lock/error).
- Menu: read info, details, reset error, pack LEDs on/off, debug/raw,
  version/info.
- Error reset with before -> after visual feedback.
- Dark dashboard theme: accent header bars, rounded bars, colored menu bullets.
- "Version / info" screen showing firmware version and build date.

### Hardware / libraries
- Display driven with Adafruit GFX + Adafruit ST7789 over hardware SPI.
- Encoder decoded with the RotaryEncoder library (software, ESP32-C3 compatible).

### Known / untested
- OneWire2 battery communication never tested on real hardware.
- Display orientation is landscape (`setRotation(1)`); portrait not done yet.
