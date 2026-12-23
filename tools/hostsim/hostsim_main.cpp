// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 TheRepairForge
// hostsim driver: loads a fixture pack, then renders every screen of the REAL firmware UI
// code (display.cpp & co., compiled for the PC) in every language, one image per screen.
// Usage: hostsim <out_dir>   -> <out_dir>/<LANG>/<nn>_<screen>.ppm  (hostsim.py makes PNGs)
// Guarded whole: PlatformIO builds every .cpp under src_dir = . (D14), this one included.
#if defined(POCKETOBI_HOSTSIM) && !defined(POCKETOBI_HOSTTEST)   // the decode tests have their own main()
#include "../../pocketobi.h"
#include "../../decode.h"
#include "../../display.h"
#include "../../cjk_render.h"
#include "../../ui_nav.h"
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#define MKDIR(p) _mkdir(p)
#else
#define MKDIR(p) mkdir(p, 0755)
#endif

// A healthy-looking 5-cell 18 V pack: illustrative values only, not a real capture.
static void fixturePack() {
  bat = BatteryData();
  bat.valid = true;
  strcpy(bat.model, "BL1850B");
  bat.commandVersion[0] = 0;
  const uint8_t rom[8] = { 0x2C, 0x41, 0x7E, 0x13, 0x00, 0x00, 0x00, 0x9A };
  memcpy(bat.romId, rom, 8);
  bat.chargeCount = 127;
  bat.mfgYear = 2021; bat.mfgMonth = 6; bat.mfgDay = 14;
  bat.asmY = 21; bat.asmM = 6; bat.asmD = 2;
  bat.capacityAh = 5.0f;
  bat.batteryType = 0;
  bat.overloadPct = 12; bat.overdischargePct = 8; bat.healthEstPct = 87;
  const float c[5] = { 3.980f, 3.978f, 3.991f, 3.962f, 3.986f };
  float sum = 0, mn = 9, mx = 0;
  for (int i = 0; i < 5; i++) { bat.cell[i] = c[i]; sum += c[i]; if (c[i] < mn) mn = c[i]; if (c[i] > mx) mx = c[i]; }
  bat.packVoltage = sum; bat.cellDiff = mx - mn;
  bat.tempCell = 22.4f; bat.tempMosfet = 23.1f; bat.boardTempValid = true;
  bat.extValid = true; bat.socRaw = 812; bat.odEventCount = 3; bat.olEventCount = 5;
  bat.odWearPct = round5up(bat.odEventCount, bat.chargeCount);
  bat.olWearPct = round5up(bat.olEventCount, bat.chargeCount);
  cellCount = 5;
}

static void savePpm(const char* path) {
  FILE* f = fopen(path, "wb");
  if (!f) { fprintf(stderr, "cannot write %s\n", path); exit(1); }
  int w = tft.width(), h = tft.height();
  fprintf(f, "P6\n%d %d\n255\n", w, h);
  for (int y = 0; y < h; y++)
    for (int x = 0; x < w; x++) {
      uint16_t p = tft.getPixel(x, y);
      uint8_t rgb[3] = { (uint8_t)(((p >> 11) & 0x1F) * 255 / 31),
                         (uint8_t)(((p >> 5) & 0x3F) * 255 / 63),
                         (uint8_t)((p & 0x1F) * 255 / 31) };
      fwrite(rgb, 1, 3, f);
    }
  fclose(f);
}

// A screen either sets the nav state for render(), or draws itself (selfDraw).
struct Screen { const char* name; void (*setup)(); bool selfDraw; };

static char g_dir[512];
static int  g_index = 0;
static void saveFrame(const char* name) {
  char path[600]; snprintf(path, sizeof(path), "%s/%02d_%s.ppm", g_dir, g_index, name);
  savePpm(path);
}

#if BOARD_HAS_TOUCH
// Calibration blocks on the touch panel: grab the intro, then the first target screen, from
// inside it (the driver's poll calls the hook, many times per screen), then the "saved" screen
// it ends on is the normal frame. The intro has the header bar in its top-right corner, the
// target screen does not: one pixel tells them apart (a whole-frame compare per poll is too slow).
static int g_calShot = 0;
static void calHook() {
  if (g_calShot == 0) { saveFrame("calibrate_intro"); g_calShot = 1; return; }
  if (g_calShot == 1 && tft.getPixel(tft.width() - 3, 3) == COL_BG) { saveFrame("calibrate_tap"); g_calShot = 2; }
}
static void sCalibrate() {
  state = SETTINGS; g_calShot = 0;
  hostsimTouchHook = calHook;
  calibrateTouch();
  hostsimTouchHook = nullptr;
}
#endif

static void sBattery(int page) { state = BATTERY; batteryPage = page; }
// A 14.4 V LXT pack (#28): 4S, cell 5 reads 0, read-only. Illustrative values, not a capture.
static void sPack14(bool locked) {
  strcpy(bat.model, "BL1415N"); bat.capacityAh = 1.5f; cellCount = 4;
  const float c[4] = { 3.950f, 3.961f, 3.953f, 3.964f };
  float sum = 0;
  for (int i = 0; i < 4; i++) { bat.cell[i] = c[i]; sum += c[i]; }
  bat.cell[4] = 0.0f; bat.packVoltage = sum; bat.cellDiff = 0.014f;
  memset(bat.msg, 0, 32);
  if (locked) { bat.msg[21] = 0x7E; bat.chargerLocked = true; }
}
// An F0513 hybrid, as on the BL1820B of PackScope #2: model silent, one temperature sensor, charger lock.
static void sHybrid() {
  strcpy(bat.model, "LXT ?");
  bat.boardTempValid = false;
  memset(bat.msg, 0, 32); bat.msg[21] = 0x7E; bat.chargerLocked = true;
}
// Replace the fixture's cells (5S) and recompute what the decoder derives from them. Illustrative values.
static void sCells(float c1, float c2, float c3, float c4, float c5) {
  const float c[5] = { c1, c2, c3, c4, c5 };
  float sum = 0, mn = 9, mx = 0;
  for (int i = 0; i < 5; i++) { bat.cell[i] = c[i]; sum += c[i]; if (c[i] < mn) mn = c[i]; if (c[i] > mx) mx = c[i]; }
  bat.packVoltage = sum; bat.cellDiff = mx - mn;
}
// A BMS that memorised a fault (latched marker), with the event counts that pick the reason line.
static void sLatched(uint16_t od, uint16_t ol, uint8_t healthPct) {
  bat.latchedFault = true; bat.odEventCount = od; bat.olEventCount = ol; bat.healthEstPct = healthPct;
}
// A toast over the Repair diagnosis, as ui_nav shows it (non-blocking here: no 900 ms wait).
static void sToast(StrId s, uint16_t col) { state = REPAIR_DIAG; render(); toast(tr(s), col, false); }
static const Screen SCREENS[] = {
  { "splash",         [] { state = LAUNCHER; drawSplash(); }, true },
  { "launcher",       [] { state = LAUNCHER; launcherIndex = 0; } },
  // Charger-locked pack: the Battery tile carries the longest verdict word (RU, 2.9.1).
  { "launcher_locked", [] { memset(bat.msg, 0, 32); bat.msg[21] = 0x7E; bat.chargerLocked = true;
                            state = LAUNCHER; launcherIndex = 0; } },
  { "battery_overview", [] { sBattery(0); } },
  { "battery_health", [] { sBattery(1); } },
  { "battery_identity", [] { sBattery(2); } },
  { "repair_diag",    [] { state = REPAIR_DIAG; } },
  // A charger lock on byte 21 (nyb 42/43 mismatch) -> lockCauses != 0, so the confirm screen
  // draws the real unlock card. Modern pack (boardTempValid stays true from the fixture).
  { "confirm_unlock", [] { memset(bat.msg, 0, 32); bat.msg[21] = 0x7E; state = CONFIRM_UNLOCK; } },
  // Same lock on the F0513 cell path (boardTempValid=false): the 2.5.1 honest caveat replaces
  // the scope line. Longest-language render here is what the warning string must fit.
  { "confirm_unlock_f0513", [] { memset(bat.msg, 0, 32); bat.msg[21] = 0x7E; bat.boardTempValid = false; state = CONFIRM_UNLOCK; } },
  { "unlock_result",  [] { state = UNLOCK_RESULT; unlockCausesBefore = LF_N34; unlockCausesAfter = 0; } },
  { "confirm_reset",  [] { state = CONFIRM_RESET; } },
  { "reset_result",   [] { state = RESET_RESULT; resetLockedBefore = true; resetLockedAfter = false; } },
  { "tools",          [] { state = TOOLS; toolIndex = 0; } },
  { "settings",       [] { state = SETTINGS; settingsIndex = 2; } },
  { "debug_raw",      [] { state = DEBUG_RAW; } },
  { "pc_bridge",      [] { state = PC_BRIDGE; bridgeActive = true; } },
  { "about",          [] { state = ABOUT; aboutEgg = 0; } },
  { "comm_error",     [] { state = COMM_ERROR; commError = CE_NO_ANSWER; } },
  { "comm_error_partial", [] { state = COMM_ERROR; commError = CE_WRITE_PARTIAL; } },   // #93 unlock refusal
  { "comm_error_read_partial", [] { state = COMM_ERROR; commError = CE_READ_PARTIAL; } },   // #94
  { "comm_error_pack_changed", [] { state = COMM_ERROR; commError = CE_PACK_CHANGED; } },
  { "bl14_overview",  [] { sPack14(false); sBattery(0); } },
  { "bl14_health",    [] { sPack14(false); sBattery(1); } },
  { "bl14_identity",  [] { sPack14(false); sBattery(2); } },
  { "bl14_repair_locked", [] { sPack14(true); state = REPAIR_DIAG; } },
  { "bl14_confirm_unlock", [] { sPack14(true); state = CONFIRM_UNLOCK; } },
  { "nopack_overview", [] { bat.valid = false; sBattery(0); } },
  { "nopack_repair",  [] { bat.valid = false; state = REPAIR_DIAG; } },
  // F0513 hybrid (D62: AA frame answers, cells from the F0513 set -> boardTempValid=false), charger-
  // locked, silent model: the overview and the Repair diagnosis carry the caveat, not "should hold".
  { "hybrid_overview", [] { sHybrid(); sBattery(0); } },
  { "hybrid_repair",  [] { sHybrid(); state = REPAIR_DIAG; } },
  // States that only one kind of pack reaches, so every string can be checked on a render (PR #48).
  // Repair diagnosis, one per finding (diagFinding): hardware faults first, then a memorised fault.
  { "repair_sense_wire", [] { sCells(3.71f, 3.70f, 0.02f, 3.72f, 3.71f); state = REPAIR_DIAG; } },
  { "repair_weak_group", [] { sCells(3.71f, 3.70f, 1.85f, 3.72f, 3.71f); state = REPAIR_DIAG; } },
  { "repair_imbalance",  [] { sCells(3.98f, 3.97f, 3.52f, 3.96f, 3.98f); state = REPAIR_DIAG; } },
  { "repair_thermistor", [] { bat.tempCell = -40.0f; state = REPAIR_DIAG; } },
  { "repair_memorised_od", [] { sLatched(3, 0, 87); state = REPAIR_DIAG; } },
  { "repair_memorised_ol", [] { sLatched(0, 5, 87); state = REPAIR_DIAG; } },
  { "repair_memorised_wear", [] { sLatched(0, 0, 38); state = REPAIR_DIAG; } },
  { "repair_memorised_unclear", [] { sLatched(0, 0, 87); state = REPAIR_DIAG; } },
  // Error register only (no charger lock): the finding points at Tools > Reset error.
  { "repair_reset_error", [] { memset(bat.msg, 0, 32); bat.locked = true; state = REPAIR_DIAG; } },
  { "unlock_working", [] { memset(bat.msg, 0, 32); bat.msg[21] = 0x7E; state = REPAIR_DIAG;
                           drawUnlockWorking(); drawUnlockProgress(2, 4); }, true },
  { "unlock_still_locked", [] { state = UNLOCK_RESULT; unlockCausesBefore = LF_N34; unlockCausesAfter = LF_N34; } },
  { "reset_still_locked", [] { state = RESET_RESULT; resetLockedBefore = true; resetLockedAfter = true; resetReread = true; } },
  { "reset_no_reread", [] { state = RESET_RESULT; resetLockedBefore = true; resetLockedAfter = true; resetReread = false; } },
  { "reset_nothing",  [] { state = RESET_RESULT; resetLockedBefore = false; resetLockedAfter = false; resetReread = true; } },
  { "pc_bridge_off",  [] { state = PC_BRIDGE; bridgeActive = false; } },
  { "toast_fix_hw",   [] { sToast(S_TOAST_FIXHW, COL_RED); }, true },
  { "toast_nothing",  [] { sToast(S_TOAST_NOTHING, COL_GREEN); }, true },
  { "toast_use_reset", [] { sToast(S_TOAST_USE_RESET, COL_YELLOW); }, true },
  { "toast_pack_changed", [] { sToast(S_TOAST_PACK_CHANGED, COL_YELLOW); }, true },
#if BOARD_HAS_TOUCH
  { "calibrate_saved", sCalibrate, true },
#endif
};

int main(int argc, char** argv) {
  const char* out = argc > 1 ? argv[1] : "out";
  MKDIR(out);
  tft.init(240, 320);
#if BOARD_TOUCH_DRIVER == TOUCH_GT911
  touch.begin();                            // the shim's fake GT911 (shim/Wire.h) must be found first
#endif
  tft.setRotation(1);                       // landscape 320x240, as setup() does
  int n = (int)(sizeof(SCREENS) / sizeof(SCREENS[0]));
  for (int k = 0; k < LANG_NUM; k++) {
    lang = LANG_AVAIL[k];
    snprintf(g_dir, sizeof(g_dir), "%s/%s", out, langCode(lang));
    MKDIR(g_dir);
    for (int i = 0; i < n; i++) {
      g_index = i;
      fixturePack();
      lastRenderedState = -1; lastBatteryPage = -1;
      tft.setFont(NULL); tft.setTextSize(1); tft.fillScreen(COL_BG);
      SCREENS[i].setup();
      if (!SCREENS[i].selfDraw) render();
      saveFrame(SCREENS[i].name);
    }
  }
  printf("hostsim: %d screens x %d languages -> %s\n", n, LANG_NUM, out);
  return 0;
}
#endif // POCKETOBI_HOSTSIM
