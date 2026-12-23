// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 TheRepairForge
// Host decode tests: the REAL read path (readAllData -> sendCommand -> OneWire) against a
// scripted pack (fakepack.h), then the REAL verdict (computeVerdict, findHardwareFault).
// Run: python tools/hostsim/hostsim.py --test     (exit code 0 = every case passed)
//
// Pack values are illustrative, chosen to sit on the edges the cases test; they are not
// captures. Commands are the ones in protocol.cpp. A case named after an issue reproduces
// the behaviour that issue reported, so a regression shows up here before a tester sees it.
// Guarded whole: PlatformIO builds every .cpp under src_dir = . (D14), this one included.
#ifdef POCKETOBI_HOSTTEST
#include "../../pocketobi.h"
#include "../../decode.h"
#include "../../unlock.h"
#include "../../protocol.h"
#include "../../bridge.h"
#include "../../ui_nav.h"
#include "fakepack.h"
#include "shim_gpio.h"
#include <cmath>

static int g_fail = 0, g_checks = 0;
static const char *g_case = "";
#define CHECK(cond) do { g_checks++; if (!(cond)) { g_fail++; \
  printf("  FAIL %s: %s (line %d)\n", g_case, #cond, __LINE__); } } while (0)
static bool near(float a, float b) { return fabsf(a - b) < 0.005f; }

// ---- Pack building blocks (bus answers, in the firmware's own frame layouts) ----
static const char *K_ROM = "33", *K_MSG = "33 AA 00", *K_MODEL = "CC DC 0C", *K_D7 = "CC D7 00 00 FF";
static const char *K_CLEAR = "CC F0 00", *K_F0513_ID = "31", *K_F0513_T = "CC 52";
static const char *K_VCELL[5] = { "CC 31", "CC 32", "CC 33", "CC 34", "CC 35" };

static Bytes rom() { return Bytes{ 21, 6, 14, 0x13, 0x00, 0x00, 0x00, 0x9A }; }
// A static frame with consistent checksums (no lock), 5 Ah, `charges` cycles.
static Bytes msgFrame(uint16_t charges, bool chargerLock) {
  uint8_t f[32] = {0}, out[32];
  f[16] = 0x05;                                   // capacity, whole-Ah encoding
  f[26] = nibbleSwap((charges >> 8) & 0x0F); f[27] = nibbleSwap(charges & 0xFF);
  buildRepairedFrame(f, out);                     // checksums right, lock nybble clear
  nybSet(out, 62, csCalc(out, 44, 47));           // byte 31: CS3 / CS4, as every recorded real frame has
  nybSet(out, 63, csCalc(out, 48, 61));
  if (chargerLock) nybSet(out, 34, 3);
  return Bytes(out, out + 32);
}
static uint16_t dK(float c) { return (uint16_t)lroundf((c + 273.15f) * 10); }   // 1/10 K
// The 29-byte D7 live answer: pack mV, five cells mV, two temperatures.
static Bytes d7(const float *cells, float t1 = 22.0f, float t2 = 23.0f) {
  Bytes b(29, 0);
  float sum = 0; for (int i = 0; i < 5; i++) sum += cells[i];
  auto put = [&](int at, uint16_t v) { b[at] = v & 0xFF; b[at + 1] = v >> 8; };
  put(0, (uint16_t)lroundf(sum * 1000));
  for (int i = 0; i < 5; i++) put(2 + 2 * i, (uint16_t)lroundf(cells[i] * 1000));
  put(14, dK(t1)); put(16, dK(t2));
  return b;
}
static Bytes mv(float v) { return le16b((uint16_t)lroundf(v * 1000)); }
static void f0513Cells(const float *c) { for (int i = 0; i < 5; i++) fakepackSet(K_VCELL[i], { mv(c[i]) }); }

static void standardPack(const char *model, bool chargerLock = false) {
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { msgFrame(127, chargerLock) });
  if (model) fakepackSet(K_MODEL, { ascii(model, 16) });   // nullptr: MODEL stays silent
}
static void f0513Pack(uint8_t lo, uint8_t hi) {       // model "BL<hi><lo>" from the 0x31 raw read
  fakepackSet(K_F0513_ID, { Bytes{ lo, hi } });
  fakepackSet(K_F0513_T, { le16b(2972) });
}
static void begin(const char *name) {
  g_case = name; printf("- %s\n", name);
  fakepackClear(); bat = BatteryData(); cellCount = 5; commError = CE_NO_ANSWER;
}
// A pack that goes silent after the F0513 id read until a 100 ms ENABLE low (fakepack.h, bench
// 2026-12-18). ENABLE starts driven low, as setup() leaves it, so its lows are seen.
static void latchPack() {
  pinMode(ENABLE_PIN, OUTPUT); digitalWrite(ENABLE_PIN, LOW);
  fakepackLatchAfterId(true, ENABLE_PIN);
}

// ---- Cases ----
static void case36FailSafe() {
  // A silent-model pack the ENABLE low does NOT release (only the 2 s idle does): nobody benched
  // the #54 packs (a BL1440, a BL1820B) with the 2.10.2 sequence. The read must still succeed,
  // through the fail-safe re-read, and the pack must not be asked again on the next refresh.
  begin("#36 fail-safe: a pack the ENABLE low does not release reads, and is asked once only");
  pinMode(ENABLE_PIN, OUTPUT); digitalWrite(ENABLE_PIN, LOW);
  fakepackLatchAfterId(true, ENABLE_PIN, false);
  fakepackSet(K_ROM, { Bytes{ 13, 2, 7, 0x13, 0x00, 0x00, 0x00, 0x5C } });   // its own ROM id
  fakepackSet(K_MSG, { msgFrame(200, false) });
  fakepackSet(K_F0513_ID, { Bytes{ 0x40, 0x14 } });
  const float c[5] = { 3.70f, 3.71f, 3.69f, 3.70f, 6.50f };
  f0513Cells(c); fakepackSet(K_F0513_T, { le16b(2972) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "LXT 14.4V") == 0 && cellCount == 4);   // voltage-class label (#43)
  CHECK(readAllData());                                   // refresh: no id read, reads at once
  CHECK(fakepackCount(K_F0513_ID) == 1 && fakepackCount(K_CLEAR) == 0);
}
static void case36ErrorFlagNoId() {
  begin("#36: silent model, error flag set (a Reset error may follow): no id read, LXT ?");
  latchPack();
  Bytes m = msgFrame(1, false);
  nybSet(m.data(), 40, 1);
  nybSet(m.data(), 43, csCalc(m.data(), 32, 40));
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { m });
  fakepackSet(K_F0513_ID, { Bytes{ 0x30, 0x18 } });
  const float c[5] = { 3.80f, 3.81f, 3.80f, 3.79f, 3.80f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(bat.locked && strcmp(bat.model, "LXT 18V") == 0);   // 5S voltage-class label (#43)
  CHECK(fakepackCount(K_F0513_ID) == 0);
}
static void caseHealthy() {
  begin("standard BL1850B, healthy");
  standardPack("BL1850B");
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "BL1850B") == 0);
  CHECK(cellCount == 5 && !packReadOnly());
  CHECK(near(bat.cell[2], 3.94f) && fabsf(bat.tempCell - 22.0f) < 0.1f);
  CHECK(bat.chargeCount == 127 && near(bat.capacityAh, 5.0f));
  int g; CHECK(findHardwareFault(&g, nullptr, 0) == HW_NONE);
  CHECK(computeVerdict() == V_HEALTHY);
}
static void caseChargerLocked() {
  begin("standard BL1850B, charger lock nybble set");
  standardPack("BL1850B", true);
  const float c[5] = { 3.80f, 3.81f, 3.80f, 3.79f, 3.80f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(bat.chargerLocked && (lockCauses(bat.msg) & LF_N34));
  CHECK(computeVerdict() == V_REPAIRABLE);
  CHECK(strcmp(verdictText(computeVerdict()), "UNLOCK") == 0);
}
static void caseErrorFlagOnly() {
  // #50: after an unlock the charger lock is gone (LOCK/CS none) but the BMS error flag
  // (nybble 40) is still set. Verdict REPAIRABLE, but its word is RESET ERROR, never UNLOCK.
  begin("standard BL1860B, error flag only, no charger lock (#50)");
  Bytes m = msgFrame(1, false);
  nybSet(m.data(), 40, 1);
  nybSet(m.data(), 43, csCalc(m.data(), 32, 40));   // CS2 covers nybble 40: keep it consistent
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { m });
  fakepackSet(K_MODEL, { ascii("BL1860B", 16) });
  const float c[5] = { 3.990f, 3.989f, 3.990f, 3.991f, 3.990f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(bat.locked && !bat.chargerLocked && lockCauses(bat.msg) == 0);
  CHECK(computeVerdict() == V_REPAIRABLE);
  CHECK(strcmp(verdictText(computeVerdict()), "RESET ERROR") == 0);
}
static void caseIntermittentFrame() {
  begin("old pack: static frame silent twice, then answers (retry)");
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { silent(32), silent(32), msgFrame(362, false) });
  const float c[5] = { 3.70f, 3.71f, 3.70f, 3.69f, 3.70f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "LXT 18V") == 0 && strcmp(bat.commandVersion, "") == 0);   // 5S label (#43)
  CHECK(fakepackCount(K_MSG) == 3);
  CHECK(computeVerdict() == V_HEALTHY);
}
static void caseD7Dropout() {
  begin("D7 answer trending to 0xFF is no read, never a verdict (#54)");
  standardPack("BL1850B");
  Bytes bad(29, 0xFF); bad[2] = 0x10; bad[3] = 0x0F;     // one cell plausible, the rest 0xFFFF
  fakepackSet(K_D7, { bad });
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);
}
// #94 M2: the cells answered, the tail of the D7 reply did not. A temperature word of 0xFFFF
// decodes to 6280 C; a healthy pack must not become a thermistor fault from a dropped tail.
static void caseD7TailDropout() {
  begin("D7 reply ending in 0xFF (temperatures unanswered) is no read, never a thermistor fault (#94 M2)");
  standardPack("BL1850B");
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  Bytes tail2 = d7(c);
  for (int i = 16; i < 29; i++) tail2[i] = 0xFF;       // second sensor and everything after it
  fakepackSet(K_D7, { tail2 });
  CHECK(!readAllData());
  int g; CHECK(findHardwareFault(&g, nullptr, 0) != HW_THERMISTOR);
  CHECK(computeVerdict() == V_UNKNOWN);

  begin("D7 reply with both temperatures unanswered is no read (#94 M2)");
  standardPack("BL1850B");
  Bytes tail1 = d7(c);
  for (int i = 14; i < 29; i++) tail1[i] = 0xFF;
  fakepackSet(K_D7, { tail1 });
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);

  begin("D7 reply: trailing bytes past the temperatures at 0xFF still read (#94 M2)");
  standardPack("BL1850B");
  Bytes tail3 = d7(c);
  for (int i = 18; i < 29; i++) tail3[i] = 0xFF;       // fields the firmware does not decode
  fakepackSet(K_D7, { tail3 });
  CHECK(readAllData());
  CHECK(computeVerdict() == V_HEALTHY);

  // Same word on the F0513 cell fallback of a standard pack: D7 silent, the cells answer on
  // CC 31..35, the temperature read CC 52 does not. Not an F0513 pack, so thermistorFault() reads it.
  begin("D7 silent, F0513 fallback cells answer, temperature unanswered -> no read (#94 M2)");
  standardPack("BL1850B");
  f0513Cells(c);                                         // K_D7 and K_F0513_T stay silent
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);

  // A marginal tail trends to 0xFF without being all-ones, and a missed answer can read 00 00
  // (#86): neither is a temperature, both were a thermistor verdict (firmware review of M2).
  begin("D7 second sensor word 0xFDE8 (trending to FF) -> no read (#94 M2)");
  standardPack("BL1850B");
  Bytes nearFF = d7(c); nearFF[16] = 0xE8; nearFF[17] = 0xFD;
  fakepackSet(K_D7, { nearFF });
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);

  begin("D7 first sensor word 00 00 (missed answer) -> no read (#94 M2)");
  standardPack("BL1850B");
  Bytes zero = d7(c); zero[14] = 0; zero[15] = 0;
  fakepackSet(K_D7, { zero });
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);

  begin("D7 sensor pinned at -30 C (dead NTC) still reads as a thermistor fault (#94 M2 control)");
  standardPack("BL1850B");
  fakepackSet(K_D7, { d7(c, -30.0f, 23.0f) });
  CHECK(readAllData());
  { int g; CHECK(findHardwareFault(&g, nullptr, 0) == HW_THERMISTOR); }

  begin("D7 silent, F0513 fallback, temperature 00 00 -> no read (#94 M2)");
  standardPack("BL1850B");
  f0513Cells(c);
  fakepackSet(K_F0513_T, { Bytes{ 0x00, 0x00 } });
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);

  // A genuine F0513 pack: its temperature gates nothing (thermistorFault() skips F0513), so a
  // silent CC 52 must not cost the whole read; the temperature is shown as unknown instead.
  begin("genuine F0513 pack, CC 52 silent -> still reads, no thermistor verdict (#94 M2)");
  f0513Pack(0x30, 0x18);
  f0513Cells(c);
  fakepackSet(K_F0513_T, { Bytes{ 0xFF, 0xFF } });
  CHECK(readAllData());
  CHECK(strcmp(bat.commandVersion, "F0513") == 0);
  CHECK(!bat.tempCellValid);
  { int g; CHECK(findHardwareFault(&g, nullptr, 0) != HW_THERMISTOR); }

  begin("D7 silent, F0513 fallback with its temperature -> reads (#94 M2 control)");
  standardPack("BL1850B");
  f0513Cells(c);
  fakepackSet(K_F0513_T, { le16b(2972) });
  CHECK(readAllData());
  CHECK(fabsf(bat.tempCell - 24.05f) < 0.1f && !bat.boardTempValid);
  CHECK(computeVerdict() == V_HEALTHY);
}
static void caseSenseWire() {
  begin("standard pack, cell 3 at 0 V on every read: sense-wire fault");
  standardPack("BL1850B");
  const float c[5] = { 3.90f, 3.91f, 0.00f, 3.90f, 3.92f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  int g; CHECK(findHardwareFault(&g, nullptr, 0) == HW_SENSE_WIRE && g == 3);
}
static void case43Bl1440() {
  begin("#43 BL1440: silent model, D7 silent, fifth F0513 reading 6.5 V -> 4S read-only");
  latchPack();
  standardPack(nullptr);                                  // MODEL silent -> "LXT ?"
  fakepackSet(K_F0513_ID, { Bytes{ 0x40, 0x14 } });      // BL14xx is never taken from the id read (#36)
  const float c[5] = { 3.70f, 3.71f, 3.69f, 3.70f, 6.50f };
  f0513Cells(c); fakepackSet(K_F0513_T, { le16b(2972) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "LXT 14.4V") == 0);            // 4S voltage-class label (#43)
  CHECK(cellCount == 4 && packReadOnly());
  CHECK(near(bat.packVoltage, 14.80f));
  CHECK(fakepackCount(K_CLEAR) == 0);                     // CLEARs only on an F0513 pack
  CHECK(computeVerdict() == V_HEALTHY);
}
static void case54F0513ReadRegression() {
  // #54: on 2.10.0 a frame-answering silent-model pack (the older F0513 generation, e.g. yukonx's
  // BL1440) issued an F0513 id read (0x31) to recover its model (#36), and the pack stopped reading.
  // 2.10.1 dropped that read ("LXT ?" again). Bench 2026-12-18 (a hybrid BL1830, 6 runs): after the
  // id read every read is silent, through seconds of traffic, until ENABLE is held low 100 ms
  // (busPowerCycle) or the bus idles 2 s; no CLEAR needed. The fakepack models that state
  // (fakepackLatchAfterId). 2.10.2: id read, then busPowerCycle, then the reads. This case fails on
  // 2.10.0 (the read fails) and on 2.10.1 (model "LXT ?"), and passes with the fix.
  begin("#54/#36 silent model, D7 answers: id read + ENABLE low -> BL1830, reads, twice");
  latchPack();
  standardPack(nullptr);
  fakepackSet(K_F0513_ID, { Bytes{ 0x30, 0x18 } });
  const float c[5] = { 3.70f, 3.71f, 3.70f, 3.69f, 3.70f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "BL1830") == 0 && strcmp(bat.commandVersion, "") == 0);
  CHECK(cellCount == 5 && !packReadOnly());
  CHECK(computeVerdict() == V_HEALTHY);
  CHECK(readAllData());                                   // a refresh reads again (same sequence)
  CHECK(strcmp(bat.model, "BL1830") == 0);
  CHECK(fakepackCount(K_F0513_ID) == 2 && fakepackCount(K_CLEAR) == 0);
}
static void case36HybridModel() {
  begin("#36 hybrid (D7 silent, F0513 cells), no lock: id read + ENABLE low -> BL1830, cells read");
  latchPack();
  standardPack(nullptr);
  fakepackSet(K_F0513_ID, { Bytes{ 0x30, 0x18 } });
  const float c[5] = { 3.45f, 3.45f, 3.46f, 3.45f, 3.45f };
  f0513Cells(c); fakepackSet(K_F0513_T, { le16b(2972) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "BL1830") == 0 && cellCount == 5);
  CHECK(near(bat.cell[2], 3.46f));
  CHECK(fakepackCount(K_CLEAR) == 0);
}
static void case36NoiseId() {
  begin("#36 id read answers noise (not a BL18 BCD number): LXT ?, reads");
  latchPack();
  standardPack(nullptr);
  fakepackSet(K_F0513_ID, { Bytes{ 0x7A, 0x03 } });
  const float c[5] = { 3.70f, 3.71f, 3.70f, 3.69f, 3.70f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "LXT 18V") == 0 && cellCount == 5);   // 5S voltage-class label (#43)
}
static void case43AmbiguousFifth() {
  // #43/D64: a silent-model pack whose fifth cell reads ~0 is ambiguous — it could be a 4S pack,
  // or a 5S pack with a broken cell-5 sense line. We must NOT assert "LXT 18V" there: the model
  // stays "LXT ?", and the sense-wire fault still speaks.
  begin("#43 silent model, fifth cell ~0: ambiguous -> stays LXT ?, sense-wire fault");
  latchPack();
  standardPack(nullptr);
  fakepackSet(K_F0513_ID, { Bytes{ 0x7A, 0x03 } });      // id read noise -> no BL18 model
  const float c[5] = { 3.70f, 3.71f, 3.70f, 3.69f, 0.00f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "LXT ?") == 0 && cellCount == 5);
  int g; CHECK(findHardwareFault(&g, nullptr, 0) == HW_SENSE_WIRE && g == 5);
}
static void caseIdentified18vHighCell5() {
  begin("identified BL1830B, D7 silent, fifth reading 7.4 V -> rejected read, not 4S (2.9.1)");
  standardPack("BL1830B");   // the ASCII test needs 7 printable bytes
  const float c[5] = { 3.60f, 3.61f, 3.60f, 3.59f, 7.40f };
  f0513Cells(c); fakepackSet(K_F0513_T, { le16b(2972) });
  CHECK(!readAllData());
  CHECK(cellCount == 5 && !packReadOnly());
  CHECK(computeVerdict() == V_UNKNOWN);
}
static void case86MissedAnswer() {
  begin("#86 F0513 BL1830: C1 and C2 answer 00 00 once -> read again, no sense-wire verdict");
  f0513Pack(0x30, 0x18);
  const float c[5] = { 3.60f, 3.61f, 3.62f, 3.60f, 3.61f };
  f0513Cells(c);
  fakepackSet(K_VCELL[0], { le16b(0), mv(3.60f) });
  fakepackSet(K_VCELL[1], { le16b(0), mv(3.61f) });
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "BL1830") == 0 && strcmp(bat.commandVersion, "F0513") == 0);
  CHECK(near(bat.cell[0], 3.60f) && near(bat.cell[1], 3.61f));
  CHECK(fakepackCount(K_VCELL[0]) == 2 && fakepackCount(K_VCELL[2]) == 1);
  CHECK(fakepackCount(K_CLEAR) == 3);                     // one after the id read, two before the cells
  int g; CHECK(findHardwareFault(&g, nullptr, 0) == HW_NONE);
  CHECK(computeVerdict() == V_HEALTHY);
}
static void case86RealZero() {
  begin("#86 F0513: C1 at 0 V on every read keeps its fault verdict");
  f0513Pack(0x30, 0x18);
  const float c[5] = { 0.00f, 3.61f, 3.62f, 3.60f, 3.61f };
  f0513Cells(c);
  CHECK(readAllData());
  CHECK(near(bat.cell[0], 0.0f));
  CHECK(fakepackCount(K_VCELL[0]) == 1 + F0513_ZERO_REREADS);
  CHECK(computeVerdict() == V_FAULT);
  int g; CHECK(findHardwareFault(&g, nullptr, 0) != HW_NONE && g == 1);   // names group 1, not 4 (#88)
}
static void case86HalfAnswer() {
  begin("#86 F0513: a re-read answered 00 FF is a no-read, never a verdict (L31)");
  f0513Pack(0x30, 0x18);
  const float c[5] = { 3.60f, 3.61f, 3.62f, 3.60f, 3.61f };
  f0513Cells(c);
  fakepackSet(K_VCELL[1], { le16b(0), Bytes{ 0x00, 0xFF } });
  CHECK(!readAllData());
  CHECK(computeVerdict() == V_UNKNOWN);
}
static void case86AllZero() {
  begin("#86 F0513: every cell 0 V -> no re-reads, no read");
  f0513Pack(0x30, 0x18);
  const float c[5] = { 0, 0, 0, 0, 0 };
  f0513Cells(c);
  CHECK(!readAllData());
  CHECK(fakepackCount(K_VCELL[0]) == 1 && fakepackCount(K_VCELL[4]) == 1);
}
// #41: some older packs switch their output on and off while ENABLE is held low for more than
// ~50 ms. After an operation the screen is drawn (~200 ms, loop() does not run), so the release
// must not wait for loop(). delay(250) stands for that screen.
static void case41ReleasedDuringScreen() {
  begin("#41: ENABLE released after a read, while the screen is drawn");
  standardPack("BL1850B");
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  pinMode(ENABLE_PIN, OUTPUT); digitalWrite(ENABLE_PIN, LOW);   // as setup() leaves it
  shimPinReset();
  CHECK(readAllData());
  delay(250);
  CHECK(!shimPinDriven(ENABLE_PIN));
  CHECK(shimPinMaxLowUs(ENABLE_PIN) <= 40000);
}
// The bus power-cycle after Reset error is a deliberate 100 ms low: it must stay whole, and the
// line must still be released once it is over.
static void case41PowerCycleKept() {
  begin("#41: Reset error keeps its 100 ms power-cycle low, then releases ENABLE");
  standardPack("BL1850B");
  pinMode(ENABLE_PIN, OUTPUT); digitalWrite(ENABLE_PIN, LOW);   // as setup() leaves it
  shimPinReset();
  resetErrors();
  CHECK(shimPinReleases(ENABLE_PIN) == 0);      // never released between its commands (30 ms gaps)
  delay(250);
  CHECK(!shimPinDriven(ENABLE_PIN));
  CHECK(shimPinReleases(ENABLE_PIN) == 1);
  uint32_t lo = shimPinMaxLowUs(ENABLE_PIN);
  CHECK(lo >= 100000 && lo <= 110000);
}

// An unlock draws its progress between the store and the bus power-cycle that commits it. That
// redraw must not let the idle timer release ENABLE inside the operation (the line stayed low
// from the store through the power-cycle in 2.9.0). delay(10) stands for the redraw.
static void progressRedraw(int, int) { delay(10); }
static void case41UnlockHeld() {
  begin("#41: an unlock never releases ENABLE between its store and its power-cycle");
  standardPack("BL1850B", true);
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  shimPinReset();
  unlockRepair(progressRedraw);
  CHECK(shimPinReleases(ENABLE_PIN) == 0);
  delay(250);
  CHECK(!shimPinDriven(ENABLE_PIN));
}
// The read before a write (Repair, then the same-pack check) must not spend the unlock's arm:
// CC F0 00 is accepted once per insertion, so the whole flow sends it exactly once.
static void case36UnlockArmOnce() {
  begin("#36: locked BL1830, silent model: Repair read + re-read + unlock send CC F0 00 once");
  latchPack();
  standardPack(nullptr, true);
  fakepackSet(K_F0513_ID, { Bytes{ 0x30, 0x18 } });
  const float c[5] = { 3.80f, 3.81f, 3.80f, 3.79f, 3.80f };
  fakepackSet(K_D7, { d7(c) });
  CHECK(readAllData());
  CHECK(readAllData());
  CHECK(strcmp(bat.model, "LXT 18V") == 0);               // charger-locked: no id read before an unlock (2.10.2); 5S label (#43)
  CHECK(fakepackCount(K_F0513_ID) == 0 && fakepackCount(K_CLEAR) == 0);
  unlockRepair(progressRedraw);
  CHECK(fakepackCount(K_CLEAR) == 1);
}
// At boot the splash holds the main loop for 1.5 s: ENABLE must not sit low through it.
static void case41BootReleased() {
  begin("#41: ENABLE is released during the boot splash");
  shimPinReset();
  enableBoot();
  delay(1500);                                  // drawSplash() + delay(1500) in setup()
  CHECK(!shimPinDriven(ENABLE_PIN));
  CHECK(shimPinMaxLowUs(ENABLE_PIN) <= 40000);
}

// PC bridge (#88): each PC frame is one transaction. PackScope's unlock sends the store, then
// TESTMODE; the low between them is what commits the frame over the bridge (2.9.0 held it the
// whole gap). A 90 ms PC gap must stay one unbroken low; a PC that stops talking gets a release.
static void bridgeFrame(const uint8_t *f, size_t n) { Serial.shimFeed(f, n); serviceBridge(); }
static void case88BridgeGapHeld() {
  begin("#88: bridge, the low between the store and the next PC frame is not cut");
  standardPack("BL1850B");
  static const uint8_t STORE[] = { 0x01, 0x02, 0x08, 0x33, 0x55, 0xA5 };
  static const uint8_t TESTMODE[] = { 0x01, 0x03, 0x09, 0x33, 0xD9, 0x96, 0xA5 };
  bridgeFrame(STORE, sizeof(STORE));
  shimPinReset();
  delay(90);                                    // USB + PackScope between two frames
  bridgeFrame(TESTMODE, sizeof(TESTMODE));
  CHECK(shimPinReleases(ENABLE_PIN) == 0);
  CHECK(shimPinMaxLowUs(ENABLE_PIN) >= 90000);
  delay(250);                                   // the PC stops talking
  CHECK(!shimPinDriven(ENABLE_PIN));
}

// ---- The unlock through the real UI path: Repair, Continue, Unlock (ui_nav activate) ----
static bool frameWritten() {                     // a 33 0F 00 transaction = a frame written to the BMS
  for (const std::string &k : fakepackLog()) if (k.rfind("33 0F 00", 0) == 0) return true;
  return false;
}
static void runRepairFlow() {
  state = LAUNCHER;
  activate(LAUNCHER, 1);                          // Repair: read + diagnosis
  if (state == REPAIR_DIAG) activate(REPAIR_DIAG, 0);       // Continue
  if (state == CONFIRM_UNLOCK) activate(CONFIRM_UNLOCK, 0); // Unlock: same-pack re-read, then the write
}
// Three 0x33 frames recorded from real packs (two posted by testers on #12 and #28, one the
// upstream emulator's capture). Every one carries valid CS3/CS4 in byte 31.
static const uint8_t REAL_FRAMES[3][32] = {
  { 0x30,0x26,0xA1,0x42,0x1F,0x58,0x00,0x00,0x94,0x94,0x32,0x61,0x23,0x42,0x01,0x1B,
    0xC1,0xD0,0x8E,0x76,0x90,0xDE,0x00,0x23,0x02,0x02,0x0E,0x03,0x00,0xC2,0x02,0x55 },
  { 0x51,0x46,0xAE,0xC5,0x1F,0x68,0x00,0x00,0xC1,0xC1,0x40,0x41,0xC0,0xC0,0x02,0x03,
    0xF0,0xA0,0x8E,0xBE,0x70,0x80,0x00,0x63,0x71,0x02,0x0E,0x34,0x00,0x14,0x00,0x49 },
  { 0xF1,0x36,0xB6,0xC3,0x18,0x58,0x00,0x00,0x94,0x94,0x40,0x21,0x01,0x80,0x02,0x0A,
    0x43,0xD0,0x8E,0x1B,0xF0,0x66,0x00,0x03,0x02,0x02,0x00,0x00,0x00,0x10,0x02,0x73 },
};
static void caseM1PartialFrameNoWrite() {
  begin("M1: a charger-locked frame whose bytes 21..31 came back FF is never written");
  Bytes f = msgFrame(127, true);
  for (int i = 21; i < 32; i++) f[i] = 0xFF;
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { f });
  fakepackSet(K_MODEL, { ascii("BL1850B", 16) });
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state != UNLOCK_RESULT);
}
static void caseM1PartialTailOnlyNoWrite() {
  begin("M1: a frame whose last two bytes came back FF is never written");
  Bytes f = msgFrame(127, true);
  f[30] = 0xFF; f[31] = 0xFF;
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { f });
  fakepackSet(K_MODEL, { ascii("BL1850B", 16) });
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state == COMM_ERROR && commError == CE_WRITE_PARTIAL);   // its own screen, not "no response" (#93)
}
static void caseM1PartialOnFreshRead() {
  begin("M1: frame whole on the diagnosis, partial on the re-read before the write -> no write");
  Bytes good = msgFrame(127, true), bad = good;
  for (int i = 24; i < 32; i++) bad[i] = 0xFF;
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { good, bad });
  fakepackSet(K_MODEL, { ascii("BL1850B", 16) });
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state == COMM_ERROR && commError == CE_WRITE_PARTIAL);   // #93
}
static void caseM1HoleInHeadOnFreshRead() {
  begin("M1: re-read before the write differs from the diagnosis (bytes 10..12 FF) -> no write");
  Bytes good = msgFrame(127, true), bad = good;
  for (int i = 10; i < 13; i++) bad[i] = 0xFF;   // outside byte 31's sums: only the comparison sees it
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { good, bad });
  fakepackSet(K_MODEL, { ascii("BL1850B", 16) });
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state == COMM_ERROR && commError == CE_WRITE_PARTIAL);   // #93
}
static void caseFreshFrameChanged() {
  begin("re-read before the write differs from the diagnosis, no byte missing -> no write, 'pack changed'");
  Bytes diag = msgFrame(127, true), fresh = msgFrame(128, true);   // one more charge counted, still whole
  fakepackSet(K_ROM, { rom() });
  fakepackSet(K_MSG, { diag, fresh });
  fakepackSet(K_MODEL, { ascii("BL1850B", 16) });
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state == COMM_ERROR && commError == CE_PACK_CHANGED);   // not "read incomplete": nothing was missing
}
// #94 (P4): the pack answered the static read, the tail of its live read did not. Not "no response /
// check wiring": the wiring works. Every screen that reads says so.
static Bytes d7Tail(const float *c) { Bytes b = d7(c); for (int i = 16; i < 29; i++) b[i] = 0xFF; return b; }
static void caseReadPartialScreens() {
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  begin("Battery: live-read tail unanswered -> 'read incomplete', not 'no response'");
  standardPack("BL1850B");
  fakepackSet(K_D7, { d7Tail(c) });
  state = LAUNCHER; activate(LAUNCHER, 0);
  CHECK(state == COMM_ERROR && commError == CE_READ_PARTIAL);

  begin("Repair: live-read tail unanswered -> 'read incomplete'");
  standardPack("BL1850B", true);
  fakepackSet(K_D7, { d7Tail(c) });
  state = LAUNCHER; activate(LAUNCHER, 1);
  CHECK(state == COMM_ERROR && commError == CE_READ_PARTIAL);

  begin("Battery refresh: second live read's tail unanswered -> 'read incomplete'");
  standardPack("BL1850B");
  fakepackSet(K_D7, { d7(c), d7Tail(c) });
  state = LAUNCHER; activate(LAUNCHER, 0);
  CHECK(state == BATTERY);
  activate(BATTERY, 0);
  CHECK(state == COMM_ERROR && commError == CE_READ_PARTIAL);

  begin("Unlock: the re-read before the write loses its tail -> no write, 'read incomplete'");
  standardPack("BL1850B", true);
  fakepackSet(K_D7, { d7(c), d7Tail(c) });
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state == COMM_ERROR && commError == CE_READ_PARTIAL);
}
static void caseM1RealFramesStillUnlock() {
  for (int n = 0; n < 3; n++) {
    begin(n == 0 ? "M1: recorded real frame #12, charger lock set -> still unlocks (one write)"
        : n == 1 ? "M1: recorded real frame #28, charger lock set -> still unlocks (one write)"
                 : "M1: recorded real frame (emulator), charger lock set -> still unlocks (one write)");
    Bytes f(REAL_FRAMES[n], REAL_FRAMES[n] + 32);
    nybSet(f.data(), 34, 3);                      // the charger lock (inside CS2, outside byte 31's ranges)
    nybSet(f.data(), 40, 0);                      // no stored failure code: the unlock is the only path
    nybSet(f.data(), 41, csCalc(f.data(), 0, 15)); nybSet(f.data(), 42, csCalc(f.data(), 16, 31));
    nybSet(f.data(), 43, csCalc(f.data(), 32, 40));   // a pure n34 lock, the case the unlock is for
    fakepackSet(K_ROM, { rom() });
    fakepackSet(K_MSG, { f, f, f });              // diagnosis, same-pack re-read, then...
    fakepackSet(K_MODEL, { ascii("BL1850B", 16) });
    const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
    fakepackSet(K_D7, { d7(c) });
    runRepairFlow();
    int writes = 0;
    for (const std::string &k : fakepackLog()) if (k.rfind("33 0F 00", 0) == 0) writes++;
    CHECK(writes == 1);
    CHECK(state == UNLOCK_RESULT);
  }
}
static void caseM3HwFaultOnFreshRead() {
  begin("M3: thermistor pinned on the re-read right before the write -> no write, back to Repair");
  standardPack("BL1850B", true);
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c, 22, 23), d7(c, -30, 23) });   // diagnosis healthy, the fresh read pinned
  runRepairFlow();
  CHECK(!frameWritten());
  CHECK(state == REPAIR_DIAG);
}
static void caseM3HealthyUnlocks() {
  begin("M3: a locked healthy pack still unlocks through the UI (one write)");
  standardPack("BL1850B", true);
  const float c[5] = { 3.95f, 3.96f, 3.94f, 3.95f, 3.96f };
  fakepackSet(K_D7, { d7(c) });
  runRepairFlow();
  CHECK(frameWritten());
  CHECK(state == UNLOCK_RESULT);
}

// DATA held low (no pull-up, or a short to GND) reads 00 everywhere: nobody answered.
static void caseDataLow() {
  begin("DATA stuck low reads 00 everywhere: No response with the wiring advice, not a partial read");
  const Bytes low(40, 0x00);
  for (const char *k : { K_ROM, K_MSG, K_MODEL, K_D7, K_F0513_ID, K_F0513_T }) fakepackSet(k, { low });
  for (const char *k : K_VCELL) fakepackSet(k, { low });
  CHECK(!readAllData());
  CHECK(!readAnswered);
  state = LAUNCHER;
  activate(LAUNCHER, 1);
  CHECK(state == COMM_ERROR && commError == CE_NO_ANSWER);
}
// One missed CC 52 answer must not fail the read, nor put the pack on the id-read skip list.
static void case36MissedTemp() {
  begin("#36 hybrid: one missed temperature answer is asked again, the pack keeps BL1830");
  latchPack();
  standardPack(nullptr);
  fakepackSet(K_ROM, { Bytes{ 14, 3, 9, 0x13, 0x00, 0x00, 0x00, 0x77 } });   // its own ROM id
  fakepackSet(K_F0513_ID, { Bytes{ 0x30, 0x18 } });
  const float c[5] = { 3.45f, 3.45f, 3.46f, 3.45f, 3.45f };
  for (Bytes missed : { silent(2), Bytes{ 0x00, 0x00 } }) {
    f0513Cells(c); fakepackSet(K_F0513_T, { missed, le16b(2972) });
    for (int i = 0; i < 2; i++) {
      CHECK(readAllData());
      CHECK(strcmp(bat.model, "BL1830") == 0);
      CHECK(bat.tempCellValid && near(bat.tempCell, 24.05f));
    }
  }
}
static void caseNoPack() {
  begin("no pack on the bus");
  CHECK(!readAllData());
  CHECK(!bat.valid && computeVerdict() == V_UNKNOWN);
  state = LAUNCHER;
  activate(LAUNCHER, 1);                          // Repair with nothing on the bus
  CHECK(state == COMM_ERROR && commError == CE_NO_ANSWER); // the plain "no response" screen (#93)
}

int main() {
  printf("PocketOBI host decode tests (fakepack)\n");
  caseHealthy(); caseChargerLocked(); caseErrorFlagOnly(); caseIntermittentFrame(); caseD7Dropout(); caseSenseWire();
  case43Bl1440(); case54F0513ReadRegression(); case36HybridModel(); case36NoiseId(); case36ErrorFlagNoId(); case36FailSafe();
  case43AmbiguousFifth(); caseD7TailDropout();
  caseIdentified18vHighCell5();
  case86MissedAnswer(); case86RealZero(); case86HalfAnswer(); case86AllZero();
  case41ReleasedDuringScreen(); case41PowerCycleKept(); case41UnlockHeld(); case36UnlockArmOnce(); case41BootReleased(); case88BridgeGapHeld();
  caseM1PartialFrameNoWrite(); caseM1PartialTailOnlyNoWrite(); caseM1PartialOnFreshRead(); caseM1HoleInHeadOnFreshRead(); caseM1RealFramesStillUnlock();
  caseM3HwFaultOnFreshRead(); caseM3HealthyUnlocks();
  caseFreshFrameChanged(); caseReadPartialScreens();
  caseNoPack(); caseDataLow(); case36MissedTemp();
  printf("%d checks, %d failed\n", g_checks, g_fail);
  return g_fail ? 1 : 0;
}
#endif // POCKETOBI_HOSTTEST
