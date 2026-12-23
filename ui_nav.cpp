// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 TheRepairForge
// PocketOBI — encoder + touch navigation (split from PocketOBI.ino, DECISIONS.md D21).
#include "pocketobi.h"
#include "protocol.h"
#include "unlock.h"
#include "decode.h"
#include "display.h"
#include "ui_nav.h"
#include "bridge.h"

// A failed readAllData(): "no response" only if the pack did not answer at all. If it answered the
// static read and a later read failed (e.g. the tail of the live read, #94), the wiring works:
// the screen says the read was incomplete, re-seat and read again.
static void readFailed() {
  commError = readAnswered ? CE_READ_PARTIAL : CE_NO_ANSWER;
  state = COMM_ERROR;
}

// A confirm screen can stay up while the pack is swapped. Re-read right before a BMS write and
// compare the ROM id: unlockRepair() builds its frame from bat.msg, so a stale read would write one
// pack's frame into another. On a different pack nothing is written and Battery shows the new one.
static bool samePackBeforeWrite() {
  uint8_t id[8];
  memcpy(id, bat.romId, sizeof(id));
  toast(tr(S_CONNECT_MSG), COL_YELLOW, false);
  if (!readAllData()) { readFailed(); return false; }
  readExtended();
  if (memcmp(id, bat.romId, sizeof(id)) != 0) {
    toast(tr(S_TOAST_PACK_CHANGED), COL_YELLOW);
    batteryPage = 0;
    state = BATTERY;
    return false;
  }
  return true;
}

// ---------- Buttons / navigation logic (V2) ----------
// Activate target `idx` on screen `s`. Shared core of every selection: the
// encoder calls it with the item under the cursor, a touch board calls it with
// the item that was tapped (tap-target, no cursor). Screens that carry a cursor
// (LAUNCHER / TOOLS / SETTINGS) act on `idx`; the others ignore it. It does NOT
// render — the caller does, exactly like handleRotate() / handleBack().
void activate(UiState s, int idx) {
  switch (s) {
    case LAUNCHER:
      switch (idx) {
        case 0: // Battery
          toast(tr(S_CONNECT_MSG), COL_YELLOW, false);
          if (readAllData()) { readExtended(); batteryPage = 0; state = BATTERY; }
          else readFailed();
          break;
        case 1: // Repair (wizard)
          toast(tr(S_CONNECT_MSG), COL_YELLOW, false);
          if (readAllData()) { readExtended(); state = REPAIR_DIAG; }
          else readFailed();
          break;
        case 2: toolIndex = 0; state = TOOLS; break;   // Tools
        case 3: aboutEgg = 0; aboutCrashDrawn = false; state = ABOUT; break;  // About (egg reset)
      }
      break;
    case BATTERY:                                      // click = refresh reading
      toast(tr(S_CONNECT_MSG), COL_YELLOW, false);
      if (readAllData()) { readExtended(); lastRenderedState = -1; }  // force a clean redraw
      else readFailed();
      break;
    case REPAIR_DIAG: {                                // continue to confirm
      switch (unlockGate(nullptr)) {                   // the same gate the confirm runs again (M3)
        case UG_HW_FAULT:   toast(tr(S_TOAST_FIXHW), COL_RED); break;           // feasibility-first: stay on diagnose
        case UG_READ_ONLY:  toast(tr(S_W_NOT_SUPPORTED), COL_YELLOW); break;    // 14.4 V: read-only (#28), lock or stored error alike
        case UG_RESET_ONLY: toast(tr(S_TOAST_USE_RESET), COL_YELLOW); break;    // only the error register: Reset error clears it
        case UG_NOTHING:    toast(tr(S_TOAST_NOTHING), COL_MUTED); break;
        case UG_FRAME:      commError = CE_WRITE_PARTIAL; state = COMM_ERROR; break;  // partial frame: nothing written, read again (#93)
        case UG_OK:         state = CONFIRM_UNLOCK; break;
      }
      break;
    }
    case CONFIRM_UNLOCK: {
      uint8_t diagMsg[32];                             // the frame the diagnosis showed
      memcpy(diagMsg, bat.msg, sizeof(diagMsg));
      if (!samePackBeforeWrite()) break;               // the gate below is judged on this fresh read
      uint8_t causes = 0;
      UnlockGate g = unlockGate(&causes);
      if (g == UG_HW_FAULT) { toast(tr(S_TOAST_FIXHW), COL_RED); state = REPAIR_DIAG; break; }   // a fault the diagnosis missed
      // Partial frame: never written. Byte 31 only covers bytes 22-30, so the fresh read must also
      // equal the diagnosis frame byte for byte: a hole in bytes 0-21 on either read shows up here.
      if (g == UG_FRAME) { commError = CE_WRITE_PARTIAL; state = COMM_ERROR; break; }   // nothing written (#93)
      if (g == UG_OK && memcmp(diagMsg, bat.msg, sizeof(diagMsg)) != 0) {
        // A byte that reads FF on one side only is a missed answer; otherwise the pack's own state
        // moved since the diagnosis (a charge counted, a flag set). Either way nothing is written.
        bool missing = false;
        for (size_t i = 0; i < sizeof(diagMsg); i++)
          if (diagMsg[i] != bat.msg[i] && (diagMsg[i] == 0xFF || bat.msg[i] == 0xFF)) missing = true;
        commError = missing ? CE_WRITE_PARTIAL : CE_PACK_CHANGED;
        state = COMM_ERROR; break;
      }
      if (g != UG_OK)       { state = BATTERY; break; }                         // nothing to repair (or 14.4 V) -> no write
      unlockCausesBefore = causes;
      drawUnlockWorking();                             // step 3/4: working (unlockRepair blocks for a few seconds)
      unlockCausesAfter = unlockRepair(drawUnlockProgress);   // write + commit + reset + re-read, step by step
      readExtended();
      state = UNLOCK_RESULT;
      lastRenderedState = -1;                          // force a clean redraw of the result
      break;
    }
    case CONFIRM_RESET:
      if (!samePackBeforeWrite()) break;               // the F0513 / 14.4 V test below now reads this pack
      if (packReadOnly() || strcmp(bat.commandVersion, "F0513") == 0) { state = TOOLS; break; }   // 14.4 V (#28) / F0513: no BMS write, defence in depth
      resetLockedBefore = bat.locked;
      resetErrors();
      resetReread = readAllData();                     // a silent re-read must not pass for "unchanged"
      resetLockedAfter = bat.locked;
      state = RESET_RESULT;
      break;
    case TOOLS:
      switch (toolAt(idx)) {                           // position on screen -> tool (Tools has 2 pages)
        case 0: bridgeActive = true; state = PC_BRIDGE; break;   // enter active by default
        case 1: ledsOn();  toast(tr(S_LEDS_ON_MSG), COL_GREEN); break;
        case 2: ledsOff(); toast(tr(S_LEDS_OFF_MSG), COL_MUTED); break;
        case 3:
          toast(tr(S_CONNECT_MSG), COL_YELLOW, false);
          if (!readAllData()) readFailed();
          else if (packReadOnly()) toast(tr(S_W_NOT_SUPPORTED), COL_YELLOW);   // 14.4 V: read-only (#28)
          // F0513: its error register is not read (decode leaves bat.locked false), so the result screen
          // could only claim "no error" without knowing it (L33). Not offered.
          else if (strcmp(bat.commandVersion, "F0513") == 0) toast(tr(S_W_NOT_SUPPORTED), COL_YELLOW);
          else state = CONFIRM_RESET;
          break;
        case 4: toast(tr(S_CONNECT_MSG), COL_YELLOW, false);
                if (readAllData()) state = DEBUG_RAW; else readFailed();
                break;
        case 5: settingsIndex = 0; state = SETTINGS; break;
      }
      break;
    case SETTINGS:
      if (idx == 0)      { cfgFlip = !cfgFlip; applyRotation();
                           prefs.putBool("flip", cfgFlip); lastRenderedState = -1; }
      else if (idx == 1) { cfgBridgeBoot = !cfgBridgeBoot; prefs.putBool("bridge", cfgBridgeBoot); }
      else if (idx == 2) { lang = langNext(lang); prefs.putInt("lang", lang);
                           lastRenderedState = -1; }   // full redraw so all text swaps
#if BOARD_TOUCH_NEEDS_CAL
      else if (idx == 3) { calibrateTouch(); lastRenderedState = -1; }  // Calibrate touch (CYD, ES3C28P)
#endif
      break;
    case ABOUT:
      if (aboutEgg > 0) { aboutEgg = 0; aboutCrashDrawn = false; lastRenderedState = -1; }  // click = dismiss egg
      else state = LAUNCHER;
      break;
    case UNLOCK_RESULT:
    case RESET_RESULT:
    case DEBUG_RAW:
    case COMM_ERROR:
      state = LAUNCHER;
      break;
    case PC_BRIDGE:
      state = TOOLS;
      break;
  }
}
// The cursor index the encoder would activate on the current screen. Screens
// without a cursor return 0 (activate() ignores idx for them).
static int currentActivationIndex(UiState s) {
  switch (s) {
    case LAUNCHER: return launcherIndex;
    case TOOLS:    return toolIndex;
    case SETTINGS: return settingsIndex;
    default:       return 0;
  }
}
// Encoder click: activate the item under the cursor on the current screen.
void handleClick() {
  activate(state, currentActivationIndex(state));
  render();
}
void handleRotate(int dir) {
  if (state == LAUNCHER)      { int p = launcherIndex; launcherIndex = (launcherIndex + dir + 4) % 4; redrawSelection(p, launcherIndex); }
  else if (state == BATTERY)  { batteryPage   = (batteryPage + dir + 3) % 3;   render(); }
  else if (state == TOOLS)    { int p = toolIndex; toolIndex = (toolIndex + dir + toolCount) % toolCount; redrawSelection(p, toolIndex); }
  else if (state == SETTINGS) { int p = settingsIndex; settingsIndex = (settingsIndex + dir + settingsCount) % settingsCount; redrawSelection(p, settingsIndex); }
  else if (state == ABOUT)          { aboutEgg++; lastRenderedState = -1; render(); }  // turn = easter egg
  else if (state == PC_BRIDGE)      { bridgeActive = !bridgeActive; render(); }  // turn = toggle bridge
  else if (state == REPAIR_DIAG)    { state = LAUNCHER;     render(); }  // turn = cancel
  else if (state == CONFIRM_UNLOCK) { state = REPAIR_DIAG;  render(); }  // turn = cancel
  else if (state == CONFIRM_RESET)  { state = TOOLS;        render(); }  // turn = cancel
}
// Back button, short press: go one screen back.
void handleBack() {
  switch (state) {
    case LAUNCHER: return;                              // already at the top
    case CONFIRM_UNLOCK:
    case UNLOCK_RESULT:  state = REPAIR_DIAG; break;
    case CONFIRM_RESET:
    case RESET_RESULT:
    case DEBUG_RAW:
    case PC_BRIDGE:
    case SETTINGS:       state = TOOLS; break;
    default:             state = LAUNCHER; break;       // Battery / Repair / Tools / About / error
  }
  render();
}
// Back button, long press: jump straight to the launcher.
void goHome() {
  if (state != LAUNCHER) { state = LAUNCHER; render(); }
}
#if BOARD_HAS_TOUCH
// The calibration / test prompts were laid out for 320x240: shift them to the middle of a bigger UI.
#define PROMPT_DX ((SCREEN_W - 320) / 2)
#define PROMPT_DY ((SCREEN_H - 240) / 2)
// ---------- Touch input (CYD, ES3C28P): tap-target, drives the shared nav core ----------
// Map a raw touch reading to screen pixels, correcting axis swap/flip and the 180-degree
// display flip (cfgFlip). The raw range depends on the controller: XPT2046 0..4095 per axis,
// FT6336 panel pixels (x 0..239, y 0..319). The TCAL_DEF_* defaults in board_config.h match each.
void mapTouch(int rawX, int rawY, int *sx, int *sy) {
  long x = map(rawY, tcXL, tcXR, 0, SCREEN_W - 1);   // screen X <- raw Y axis (calibration in NVS)
  long y = map(rawX, tcYT, tcYB, 0, SCREEN_H - 1);   // screen Y <- raw X axis
  if (cfgFlip) { x = SCREEN_W - 1 - x; y = SCREEN_H - 1 - y; }                 // screen rotated 180 in settings
  *sx = constrain((int)x, 0, SCREEN_W - 1);
  *sy = constrain((int)y, 0, SCREEN_H - 1);
}
// Brief visual acknowledgement at the tap point: a touch panel gives no mechanical
// click, so a ring is drawn and shown for a moment before the screen reacts. The
// next render() (always called after dispatch) clears it.
void touchFeedback(int x, int y) {
  tft.drawCircle(x, y, 10, COL_ACCENT);
  tft.drawCircle(x, y,  7, COL_ACCENT);
  delay(40);
}
// Calibration intro (#83): say what is about to happen, start on an OK tap. The tap is taken
// ANYWHERE on the panel, not hit-tested on the button: calibration is opened precisely when the
// mapping may be wrong, so a hit test could make OK unreachable. Existing strings only (title,
// "Tap the target", "Tap: continue"); the three targets are shown as a picture, not in words.
// The way out does not depend on where a tap lands either (yukonx, #43): with no tap for
// CAL_INTRO_MS the intro returns false and the calibration in NVS stays as it was. A bar under OK
// empties over that time, so the exit is visible without a new string.
static const unsigned long CAL_INTRO_MS = 5000;
static bool calibrateIntro() {
  tft.fillScreen(COL_BG);
  drawHeader(tr(S_CALIBRATE), iconSettings);
  // A small screen with the three targets in their corners, numbered in tap order.
  const int pw = 96, ph = 64, px = (SCREEN_W - pw) / 2, py = HEADER_H + SP_3;
  tft.drawRoundRect(px, py, pw, ph, RADIUS_SM, COL_BORDER);
  const int m = 11;
  const int cx[3] = { px + m, px + pw - 1 - m, px + m };
  const int cy[3] = { py + m, py + m, py + ph - 1 - m };
  tft.setFont(NULL); tft.setTextSize(1);
  for (int i = 0; i < 3; i++) {
    tft.drawCircle(cx[i], cy[i], 5, COL_ACCENT);
    tft.drawFastHLine(cx[i] - 8, cy[i], 17, COL_ACCENT);
    tft.drawFastVLine(cx[i], cy[i] - 8, 17, COL_ACCENT);
    tft.setTextColor(COL_MUTED);
    tft.setCursor(cx[i] + (i == 1 ? -18 : 12), cy[i] + (i == 2 ? -12 : 4));
    tft.print(i + 1);
  }
  gfxCenter(FONT_LEVEL3, SCREEN_W / 2, py + ph + SP_3 + 14, tr(S_CAL_TAP), COL_TEXT);
  const int bw = 120, by = SCREEN_H - FOOTER_H - SP_3 - BTN_H;
  drawButton((SCREEN_W - bw) / 2, by, bw, BTN_H, "OK", true);
  const int barX = (SCREEN_W - bw) / 2, barY = by + BTN_H + 3, barH = 6;   // in the gap above the footer
  drawProgress(barX, barY, bw, barH, 100, COL_ACCENT);
  drawFooterHint(tr(S_T_TAP_CONTINUE));
  while (touch.touched()) delay(10);          // release the tap that opened Calibrate first
  delay(60);
  const unsigned long t0 = millis();          // the countdown starts once the opening tap is released
  int shown = 100;
  for (;;) {                                  // then wait for a firm tap, anywhere, or the timeout
    if (touch.touched()) { TS_Point p = touch.getPoint(); if (p.z >= TOUCH_Z_MIN) break; }
    const unsigned long el = millis() - t0;
    if (el >= CAL_INTRO_MS) return false;     // no tap: back to Settings, calibration unchanged
    const int pct = 100 - (int)(el * 100 / CAL_INTRO_MS);
    if (pct != shown) { shown = pct; drawProgress(barX, barY, bw, barH, pct, COL_ACCENT); }
    delay(5);
  }
  while (touch.touched()) delay(10);          // and its release, so it is not target 1
  delay(150);
  return true;
}
// On-device touch calibration: after the intro, tap three corner targets, recompute the four
// corner raw values (edge-extrapolated from a 20px inset) and persist them to NVS. Called
// from Settings > Calibrate; blocks until done, then the caller redraws.
void calibrateTouch() {
  const int M = 20;
  const int tx[3] = { M, SCREEN_W - 1 - M, M };       // TL, TR, BL target centres
  const int ty[3] = { M, M, SCREEN_H - 1 - M };
  int rx[3], ry[3];
  if (!calibrateIntro()) return;              // timed out: nothing measured, nothing written
  for (int i = 0; i < 3; i++) {
    tft.fillScreen(COL_BG);
    tft.setTextSize(1); tft.setTextColor(COL_TEXT, COL_BG);
    tft.setCursor(84 + PROMPT_DX, 108 + PROMPT_DY); tft.print(tr(S_CAL_TAP));
    tft.setTextColor(COL_MUTED, COL_BG);
    tft.setCursor(140 + PROMPT_DX, 128 + PROMPT_DY); tft.printf("%d / 3", i + 1);
    tft.drawCircle(tx[i], ty[i], 9, COL_ACCENT);
    tft.drawFastHLine(tx[i] - 13, ty[i], 27, COL_ACCENT);
    tft.drawFastVLine(tx[i], ty[i] - 13, 27, COL_ACCENT);
    while (touch.touched()) delay(10);        // release the selecting/previous touch first
    delay(60);
#if TOUCH_TEST_MENU
    if (i == 0) {
      tft.setTextColor(COL_MUTED, COL_BG);
      tft.setCursor(72 + PROMPT_DX, 148 + PROMPT_DY); tft.print("Hold 2 s: touch test only");
    }
#endif
    for (;;) {                                // wait for a firm tap
      if (touch.touched()) { TS_Point p = touch.getPoint();
        if (p.z >= TOUCH_Z_MIN) { rx[i] = p.x; ry[i] = p.y; break; } }
      delay(5);
    }
#if TOUCH_TEST_MENU
    if (i == 0) {                             // still held after 2 s: test only, keep the calibration
      const unsigned long t0 = millis();
      while (touch.touched() && millis() - t0 < 2000) delay(10);
      if (touch.touched()) { touchTest(); return; }
    }
#endif
    tft.fillCircle(tx[i], ty[i], 6, COL_GREEN);
    while (touch.touched()) delay(10);        // wait for release before the next target
    delay(150);
  }
  // Axis map: screen X <- raw Y, screen Y <- raw X. Extrapolate the inset to the edges.
  long rawY_L = (ry[0] + ry[2]) / 2, rawY_R = ry[1];   // left (TL,BL) / right (TR)
  long rawX_T = (rx[0] + rx[1]) / 2, rawX_B = rx[2];   // top (TL,TR) / bottom (BL)
  int spanX = (SCREEN_W - 1 - M) - M, spanY = (SCREEN_H - 1 - M) - M;
  tcXL = rawY_L - (rawY_R - rawY_L) * M / spanX;
  tcXR = rawY_R + (rawY_R - rawY_L) * M / spanX;
  tcYT = rawX_T - (rawX_B - rawX_T) * M / spanY;
  tcYB = rawX_B + (rawX_B - rawX_T) * M / spanY;
  // The targets were drawn in the rotated frame, so with cfgFlip on the four ends above already hold
  // the 180-degree turn, and mapTouch() would apply it a second time (#55). Swapping each pair stores
  // the unflipped mapping: map(r, b, a) == W-1 - map(r, a, b). NVS then always holds the panel's own
  // frame, and toggling Flip afterwards needs no new calibration.
  if (cfgFlip) {
    int t = tcXL; tcXL = tcXR; tcXR = t;
    t = tcYT; tcYT = tcYB; tcYB = t;
  }
  prefs.putInt("tcXL", tcXL); prefs.putInt("tcXR", tcXR);
  prefs.putInt("tcYT", tcYT); prefs.putInt("tcYB", tcYB);
  tft.fillScreen(COL_BG); tft.setTextColor(COL_GREEN, COL_BG); tft.setTextSize(2);
  tft.setCursor(96 + PROMPT_DX, 108 + PROMPT_DY); tft.print(tr(S_CAL_SAVED)); delay(700);
#if TOUCH_TEST_MENU
  touchTest();                                // check the new calibration straight away
#endif
}
#if TOUCH_TEST_MENU
// Touch test (ES3C28P test builds): five targets, a dot where each tap is mapped, the raw and
// mapped coordinates on screen and on the serial log. Never navigates. A point the driver did
// not trust (getPoint z = 0) is drawn grey and logged as REJECTED. Hold 2 s anywhere to leave.
// English only, like the Debug screen (D33).
void touchTest() {
  const int M = 20;
  const int tx[5] = { M, SCREEN_W - 1 - M, M, SCREEN_W - 1 - M, SCREEN_W / 2 };   // TL, TR, BL, BR, centre
  const int ty[5] = { M, M, SCREEN_H - 1 - M, SCREEN_H - 1 - M, SCREEN_H / 2 };
  tft.fillScreen(COL_BG);
  tft.setTextSize(1); tft.setTextColor(COL_TEXT, COL_BG);
  tft.setCursor(88 + PROMPT_DX, 96 + PROMPT_DY);  tft.print("Touch test: tap each target");
  tft.setTextColor(COL_MUTED, COL_BG);
  tft.setCursor(112 + PROMPT_DX, 140 + PROMPT_DY); tft.print("Hold 2 s to exit");
  for (int i = 0; i < 5; i++) {
    tft.drawCircle(tx[i], ty[i], 9, COL_ACCENT);
    tft.drawFastHLine(tx[i] - 13, ty[i], 27, COL_ACCENT);
    tft.drawFastVLine(tx[i], ty[i] - 13, 27, COL_ACCENT);
  }
  Serial.println("touch test: raw x,y (panel) -> map x,y (screen), ev 0=down 2=contact");
  while (touch.touched()) delay(10);         // release the tap that opened the test
  delay(100);
  for (;;) {
    if (!touch.touched()) { delay(5); continue; }
    const TS_Point p = touch.getPoint();
    int sx, sy;
    mapTouch(p.x, p.y, &sx, &sy);
    const bool ok = p.z >= TOUCH_Z_MIN;
    const bool none = !ok && p.x == 0 && p.y == 0;   // no usable sample at all: no dot to draw
    if (!none) tft.fillCircle(sx, sy, 4, ok ? COL_RED : COL_MUTED);
    tft.fillRect(0, SCREEN_H - 16 - 32, SCREEN_W, 12, COL_BG);   // the BL/BR targets sit lower, keep them
    tft.setTextColor(COL_TEXT, COL_BG); tft.setCursor(40, SCREEN_H - 46);
    tft.printf("raw %3d,%3d  map %3d,%3d  ev %u%s", p.x, p.y, sx, sy, touch.lastEvent, ok ? "" : " REJ");
    Serial.printf("raw %d,%d  map %d,%d  ev %u%s\n", p.x, p.y, sx, sy, touch.lastEvent,
                  ok ? "" : "  REJECTED");
    const unsigned long t0 = millis();         // one dot per tap; a long hold leaves the test
    while (touch.touched()) {
      if (millis() - t0 > 2000) { while (touch.touched()) delay(10); return; }
      delay(10);
    }
    delay(60);
  }
}
#endif
// The tapped target for the current screen. Cursor screens map a tap to the item
// under the finger; the rest ignore the index (tap = their primary action).
int touchHitIndex(UiState s, int sx, int sy) {
  return touchHit(s, sx, sy);              // geometry owned by display.cpp (the code that draws the items)
}
// Poll the touch panel and dispatch one tap on touch-down. Tapping the title bar
// acts as Back (the CYD has no physical back button); everywhere else a tap goes
// straight to activate(), the same nav core the encoder uses.
void serviceTouch() {
  bool now = touch.touched();
  if (now && !touchDown && millis() - lastTouchMs > 200) {
    TS_Point p = touch.getPoint();
    if (p.z < TOUCH_Z_MIN) return;                 // ghost / too-light touch: ignore, stay un-latched
    touchDown = true;
    lastTouchMs = millis();
    int sx, sy;
    mapTouch(p.x, p.y, &sx, &sy);
#if TOUCH_DEBUG
    // Calibration aid: show where the tap lands, print raw+mapped, do NOT navigate.
    tft.fillCircle(sx, sy, 4, COL_RED);
    tft.fillRect(0, SCREEN_H - 16, SCREEN_W, 16, COL_BG);
    tft.setTextSize(1); tft.setTextColor(COL_TEXT, COL_BG); tft.setCursor(2, SCREEN_H - 12);
    tft.printf("raw %4d,%4d  map %3d,%3d", p.x, p.y, sx, sy);
    Serial.printf("raw %d,%d  map %d,%d\n", p.x, p.y, sx, sy);
    return;
#endif
    touchFeedback(sx, sy);                                             // acknowledge the tap
    lastRenderedState = -1;                                            // force a full redraw so the feedback ring is erased
    if (sy < HEADER_H && state != LAUNCHER) { handleBack(); return; }  // tap header = back
    if (state == BATTERY) {                        // page nav: side edges = prev/next, centre = refresh
      if (sx < 64)       { handleRotate(-1); return; }
      else if (sx > SCREEN_W - 1 - 64) { handleRotate(+1); return; }   // mirror of the left edge (255 at 320 wide)
    }
    if (state == PC_BRIDGE) { handleRotate(1); return; }   // tap body = toggle bridge active
    if (state == ABOUT) {                                  // easter egg
      if (aboutEgg > ABOUT_EGG_N) { activate(ABOUT, 0); render(); }  // in the guru crash: tap dismisses to About
      else handleRotate(1);                                          // otherwise: tap advances the egg
      return;
    }
    if (state == CONFIRM_UNLOCK || state == CONFIRM_RESET) {    // buttons only (never a stray write)
      const int b = touchHitIndex(state, sx, sy);
      if (b == 1)      { activate(state, 0); render(); }        // primary: unlock / reset
      else if (b == 0) handleRotate(1);                          // Cancel: same as turning the encoder
      else             render();                                 // elsewhere: nothing, erase the ring
      return;
    }
    if (state == TOOLS && touchHitIndex(state, sx, sy) == TOUCH_NEXT_PAGE) {   // tap under the rows = other page
      toolIndex = (toolIndex < 3) ? 3 : 0; render(); return;
    }
    if (state == SETTINGS && touchHitIndex(state, sx, sy) < 0) { render(); return; }   // under the rows: nothing
    activate(state, touchHitIndex(state, sx, sy));
    render();
  } else if (!now) {
    touchDown = false;
  }
}
#endif // BOARD_HAS_TOUCH
