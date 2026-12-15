#pragma once
// Board selection + per-board pin map. This lives in a real header ON PURPOSE:
// PlatformIO's .ino->.cpp converter relocates #define directives, which breaks the
// exclusivity of an #if/#elif pin-selection chain when it sits inside the .ino (both
// board blocks end up compiled, last-wins -> wrong pinout). A .h is included verbatim
// by both PlatformIO and the Arduino IDE, so the chain stays exclusive. Keep the
// board pin map here; the sketch only consumes the resulting macros.

// ================= BOARD SELECTION =================
// PocketOBI runs on more than one carrier board. Exactly one is selected here,
// as a plain #define so "open PocketOBI.ino in the Arduino IDE and flash" works
// with no external build config; a PlatformIO/CI build can override it with
// -DPOCKETOBI_BOARD=BOARD_xxx. A board differs only in the BOARD HEADER below
// (pins) and in which input device it carries (capability flags) — never in the
// logic. This is the XGT seam of REPO_MAP.md, generalised to a second board.
#define BOARD_LXT_C3 1   // ESP32-C3 SuperMini + ST7789 + EC11 encoder (shipping product)
#define BOARD_CYD    2   // "Cheap Yellow Display" ESP32-2432S028R: ST7789 + XPT2046 touch (dev/alt)
#define BOARD_ES3C28P 3  // LCDWiki ES3C28P: ESP32-S3 + ILI9341V + FT6336G capacitive touch (D48)
#define BOARD_S3_ST7796U 5  // ESP32-S3-DevKitC-1 + ST7796U 320x480 + GT911 capacitive touch (touch only, no encoder)

// Touch driver, one selector per board (D48): never two booleans. The sketch includes and
// instantiates the driver this names; the logic only calls touch.touched() / touch.getPoint().
#define TOUCH_NONE    0   // no touch input
#define TOUCH_XPT2046 1   // resistive, on its own SPI bus (CYD)
#define TOUCH_FT6336  2   // capacitive, on I2C, reports pixels (ES3C28P, touch_ft6336.h)
#define TOUCH_GT911   3   // capacitive, on I2C (16-bit registers), reports pixels (touch_gt911.h)

// Optional LOCAL board override (gitignored, never committed): drop a file
// "board_local.h" next to this header containing e.g.
//     #define POCKETOBI_BOARD BOARD_CYD
// to build for a non-default board WITHOUT editing this tracked file.
// An explicit build flag (-DPOCKETOBI_BOARD=... from a PlatformIO env or CI)
// takes precedence: board_local.h is only consulted when nothing defined it
// yet, so a per-env build is deterministic even on a machine that carries a
// board_local.h. The Arduino IDE (no build flag) still honours the file.
#if !defined(POCKETOBI_BOARD) && defined(__has_include)
#  if __has_include("board_local.h")
#    include "board_local.h"
#  endif
#endif

#if !defined(POCKETOBI_BOARD)
#  define POCKETOBI_BOARD BOARD_LXT_C3   // default = the shipping product; override via board_local.h
#endif

// Capability flags — test the CAPABILITY, not the board id, in the logic below,
// so a future third board reuses the same #if without editing every call site.
#define BOARD_HAS_ENCODER (POCKETOBI_BOARD == BOARD_LXT_C3)
#define BOARD_HAS_TOUCH   (BOARD_TOUCH_DRIVER != TOUCH_NONE)

// ================= BOARD HEADER =================
// Every GPIO assignment lives here, nowhere else. A new board adds one branch.
// Three sub-blocks per board: battery bus / input device / display. Each branch also
// sets the per-board capability selectors: BOARD_TOUCH_DRIVER (a TOUCH_* value),
// BOARD_TOUCH_NEEDS_CAL (1 = Settings > Calibrate is offered), PANEL_ILI9341
// (1 = write the ILI9341 MADCTL orientation in applyRotation()) and PANEL_INVERT
// (1 = the panel needs display inversion ON for correct colours, setup()) and
// PANEL_ILI9341_INIT (1 = send the ILI9341 power / VCOM / gamma registers after tft.init(), setup()).
#if POCKETOBI_BOARD == BOARD_LXT_C3
// --- PocketOBI-LXT (ESP32-C3 SuperMini) — the shipping product ---
// --- Battery bus ---
#define ONEWIRE_PIN 3
#define ENABLE_PIN  4
// --- Input: rotary encoder (EC11) + secondary "back" button ---
#define ENC_A    5
#define ENC_B    6
#define ENC_BTN  7
#define BACK_BTN 2   // module "KO" secondary button: short = back, long = home
// --- Display: ST7789 TFT (SPI) ---
#define TFT_CS   21
#define TFT_DC   20
#define TFT_RST  10
#define TFT_MOSI 1   // SDA
#define TFT_SCLK 0   // SCL
// --- Capabilities: no touch, no calibration, ST7789 orientation ---
#define BOARD_TOUCH_DRIVER    TOUCH_NONE
#define BOARD_TOUCH_NEEDS_CAL 0
#define PANEL_ILI9341         0
#define PANEL_INVERT          0
#define PANEL_ILI9341_INIT    0

#elif POCKETOBI_BOARD == BOARD_CYD
// --- CYD ESP32-2432S028R, dual-USB (USB-C + micro) revision (dev/alt target) ---
// Confirmed from this board's silkscreen: CN1 = {GND, IO22, IO27, 3V3}, and IO27
// being broken out means the backlight is on GPIO21 (not 27) -> both 22 and 27 are
// free. CN1 is therefore the whole pack connector on one 4-pin header:
//   GND | DATA(22) | ENABLE(27) | 3V3 (for the two 470 ohm pull-ups)
// --- Battery bus (CN1) ---
#define ONEWIRE_PIN 22   // CN1 IO22, + 470 ohm pull-up to 3V3
#define ENABLE_PIN  27   // CN1 IO27, + 470 ohm pull-up to 3V3
// --- Input: resistive touch (XPT2046, its OWN SPI bus). No encoder, no back button. ---
#define TOUCH_CLK  25
#define TOUCH_MOSI 32
#define TOUCH_MISO 39
#define TOUCH_CS   33
#define TOUCH_IRQ  36
// --- Display: ST7789 TFT (HSPI) — SAME driver as the C3 board, different pins ---
#define TFT_CS   15
#define TFT_DC    2
#define TFT_RST  -1   // tied to the board reset on this carrier
#define TFT_MOSI 13
#define TFT_SCLK 14
#define TFT_BL   21   // backlight: driven HIGH in setup(), else the panel stays black
// Some dual-USB CYDs ship with an ILI9341 panel instead of the ST7789. The ST7789
// init drives it fine, but its MADCTL reads differently: mirrored image, red/blue
// swapped. Set CYD_ILI9341 1 (board_local.h, or -D from the cyd-ili9341 env) for
// those boards; the firmware then writes the ILI9341 orientation (applyRotation()).
#ifndef CYD_ILI9341
#define CYD_ILI9341 0
#endif
// --- Capabilities ---
#define BOARD_TOUCH_DRIVER    TOUCH_XPT2046
#define BOARD_TOUCH_NEEDS_CAL 1
#define PANEL_ILI9341         CYD_ILI9341
#define PANEL_INVERT          0
#define PANEL_ILI9341_INIT    0
// Factory touch calibration (raw XPT2046 -> screen pixels, see ui_nav.cpp). Measured on the
// bench; Settings > Calibrate overwrites them in NVS.
#define TCAL_DEF_X_LEFT   3765   // raw Y at screen x=0   (left edge)
#define TCAL_DEF_X_RIGHT   235   // raw Y at screen x=319 (right edge)
#define TCAL_DEF_Y_TOP     415   // raw X at screen y=0   (top edge)
#define TCAL_DEF_Y_BOTTOM 3751   // raw X at screen y=239 (bottom edge)

#elif POCKETOBI_BOARD == BOARD_ES3C28P
// --- LCDWiki ES3C28P: ESP32-S3 (16 MB flash, PSRAM unused), ILI9341V 240x320, FT6336G touch ---
// Native USB on the Type-C. Pack read bench-tested on our own board (D48). GPIO3 is an S3
// strapping pin (JTAG source select), pulled up at boot by its resistor: harmless while the
// JTAG-select eFuse is not burnt.
// --- Battery bus: Expand socket pins 1-2; the pull-ups' 3V3 and GND come from the I2C socket
// pins 1-2 (its IO15/IO16 are the touch bus, leave them). Wiring: HARDWARE_ES3C28P.md ---
#define ONEWIRE_PIN 2    // DATA, + 470 ohm pull-up to 3V3
#define ENABLE_PIN  3    // ENABLE, + 470 ohm pull-up to 3V3
// --- Input: capacitive touch (FT6336G on I2C, no encoder, no back button) ---
#define TOUCH_SDA  16
#define TOUCH_SCL  15
#define TOUCH_RST  18    // active low: pulsed once in begin()
#define TOUCH_INT  17    // active low while touched; optional, not read (the sketch polls over I2C)
// --- Display: ILI9341V (SPI, hardware) ---
#define TFT_CS   10
#define TFT_DC   46      // strapping pin on the S3, driven by the display after boot
#define TFT_RST  -1      // tied to the chip reset on this carrier
#define TFT_MOSI 11
#define TFT_SCLK 12      // MISO not wired to the sketch (no read-back)
#define TFT_BL   45      // backlight: driven HIGH in setup(), else the panel stays black
// --- Capabilities ---
#define BOARD_TOUCH_DRIVER    TOUCH_FT6336
#define BOARD_TOUCH_NEEDS_CAL 1   // a capacitive panel reports pixels; Settings > Calibrate refines the defaults below
#define PANEL_ILI9341         1
// The ES3C28P's ILI9341V shows every colour inverted with inversion OFF (tester photos, #22:
// near-black background drawn cream, teal header salmon, green bars magenta).
#define PANEL_INVERT          1
// tft.init() is the ST7789 sequence: on this ILI9341V it leaves power, VCOM and gamma at their reset
// values (tester: near-black drawn grey-blue). The generic Adafruit ILI9341 values were tried in test5
// and broke the picture on this module (noise lines, then horizontal stripes on every redraw), so they
// stay OFF here until the board vendor's own init values are known.
#define PANEL_ILI9341_INIT    0
// Factory touch calibration, measured by the community tester (one board, Settings > Calibrate,
// then the five-target touch test landed on every target). The FT6336 reports pixels in the
// panel's native portrait frame (x 0..239, y 0..319): screen X follows raw Y, screen Y follows
// raw X REVERSED on this module (the identity guess of the first builds was wrong).
#define TCAL_DEF_X_LEFT     4    // raw Y at screen x=0   (left edge)
#define TCAL_DEF_X_RIGHT  315    // raw Y at screen x=319 (right edge)
#define TCAL_DEF_Y_TOP    206    // raw X at screen y=0   (top edge)
#define TCAL_DEF_Y_BOTTOM  10    // raw X at screen y=239 (bottom edge)

#elif POCKETOBI_BOARD == BOARD_S3_ST7796U
// --- ESP32-S3-DevKitC-1 + 3.5" ST7796U 320x480 module (SPI mode) + GT911 capacitive touch ---
// Touch only: no encoder, no back button (like the ES3C28P). The UI fills the whole 480x320 landscape
// panel (SCREEN_W/SCREEN_H below). Wiring and the module's resistor mod: README, "Alternative board:
// ESP32-S3-DevKitC-1 + ST7796U + GT911". Contributed and bench-tested by yukonx (issue #43), one board.
// --- Battery bus on GPIO2/GPIO3 (yukonx, #43). Up to 2.9.x it was on GPIO45/46: S3 strapping pins that
//     the pull-ups held HIGH at reset, and GPIO45 high selects a 1.8 V flash supply unless the VDD_SPI
//     eFuse forces it. GPIO3 is a strapping pin too, but only for the JTAG source, read only when the
//     JTAG-select eFuse is burnt (not on a stock DevKitC-1), as on the ES3C28P. GPIO2/GPIO3 are also
//     the module's DB1/DB4 parallel lines, unused in SPI mode: those module pins stay unconnected. ---
#define ONEWIRE_PIN 2    // DATA, + 470 ohm pull-up to 3V3
#define ENABLE_PIN  3    // ENABLE, + 470 ohm pull-up to 3V3
// --- Input: capacitive touch (GT911 on I2C, address 0x5D or 0x14 is probed) ---
#define TOUCH_SDA  42
#define TOUCH_SCL  41
#define TOUCH_INT  40    // driven low during the reset pulse to select address 0x5D
#define TOUCH_RST  15    // silkscreen "CPT_CS" on the module: the GT911 reset line
// --- Display: ST7796U (SPI, hardware FSPI pins) ---
#define TFT_CS   10
#define TFT_DC    9
#define TFT_RST  14
#define TFT_MOSI 11
#define TFT_SCLK 12
#define TFT_BL    4      // backlight switch is a high-side P-MOS on this module: LOW = on
#define TFT_BL_ON LOW
// --- Panel geometry: native portrait size 320x480, used in landscape (480x320). A UI smaller than the
//     panel is centred through the offsets (narrow_render.h, PanelST7789): 0 when the sizes are equal. ---
#define PANEL_W        480
#define PANEL_H        320
#define SCREEN_W       480   // UI size (ui_theme.h); 320x240 on the other boards
#define SCREEN_H       320
#define PANEL_X_OFFSET ((PANEL_W - SCREEN_W) / 2)
#define PANEL_Y_OFFSET ((PANEL_H - SCREEN_H) / 2)
// --- Capabilities ---
#define BOARD_TOUCH_DRIVER    TOUCH_GT911
#define BOARD_TOUCH_NEEDS_CAL 1   // Settings > Calibrate refines the defaults below
#define TOUCH_SWAP_XY         0   // 1 = the GT911 reports X/Y the other way round (see TOUCH_TEST_MENU)
// The ST7796 landscape MADCTL is the same MV|BGR (0x28) / MX|MY|MV|BGR (0xE8) as the ILI9341 path in
// applyRotation(), so that path is reused.
#define PANEL_ILI9341         1
#define PANEL_INVERT          0
#define PANEL_ILI9341_INIT    0
#define PANEL_ST7796_INIT     1   // ST7796 power / gamma sequence after tft.init() (display.cpp)
// Touch calibration defaults (bench-measured): with MV and no mirror, screen X follows the GT911's raw Y
// (panel long axis) and screen Y its raw X, both in the same direction.
#define TCAL_DEF_X_LEFT     0    // raw Y at screen x=0              (left edge)
#define TCAL_DEF_X_RIGHT  479    // raw Y at screen x=SCREEN_W-1     (right edge)
#define TCAL_DEF_Y_TOP      0    // raw X at screen y=0              (top edge)
#define TCAL_DEF_Y_BOTTOM 319    // raw X at screen y=SCREEN_H-1     (bottom edge)

#else
#  error "POCKETOBI_BOARD must be BOARD_LXT_C3, BOARD_CYD, BOARD_ES3C28P or BOARD_S3_ST7796U"
#endif

// Backlight "on" level: HIGH unless a board says otherwise (BOARD_S3_ST7796U drives a P-MOS, LOW = on).
#if defined(TFT_BL) && !defined(TFT_BL_ON)
#define TFT_BL_ON HIGH
#endif
