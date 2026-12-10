// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
// Copyright (c) 2026 TheRepairForge
#pragma once
#include "pocketobi.h"

uint8_t nybGet(const uint8_t *d, uint8_t n);
void nybSet(uint8_t *d, uint8_t n, uint8_t v);
uint8_t csCalc(const uint8_t *d, uint8_t s, uint8_t e);
uint8_t lockCauses(const uint8_t *frame);
void buildRepairedFrame(const uint8_t *in, uint8_t *out);
bool frameIntact(const uint8_t *frame);
// Whether the pack just read may get the unlock write, and if not, why. One predicate for the
// Repair screen and for the confirm, judged on the latest read (the confirm re-reads first).
enum UnlockGate { UG_OK, UG_HW_FAULT, UG_READ_ONLY, UG_RESET_ONLY, UG_NOTHING, UG_FRAME };
UnlockGate unlockGate(uint8_t *causes);
void ow33(const uint8_t *data, uint8_t dataLen, uint8_t *rsp, uint8_t rspLen);
void writeFrame(const uint8_t *frame);
// Progress hook for the Working screen: called before each step (1..total) and once at the end
// (total/total). Optional; the protocol sequence is the same with or without it.
typedef void (*UnlockProgress)(int step, int total);
uint8_t unlockRepair(UnlockProgress progress = nullptr);
