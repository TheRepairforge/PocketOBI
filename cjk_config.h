#pragma once
// Language build capabilities (DECISIONS.md D19, D58). TWO independent flags:
//   ENABLE_CJK  0 (default) = no CJK code, strings or glyphs compiled in; the binary
//                 matches a build without this feature.
//               1 = the UTF-8 renderer (cjk_render.cpp) and, by default, every CJK
//                 language (JA, KO, ZH, ZH_TW: glyphs_<lang>.h + strings_<lang>.h);
//                 ENABLE_JA/KO/ZH/ZH_TW below pick them one by one.
//   ENABLE_EU   1 (default) = FR/DE/ES selectable. 0 = not offered in Settings (their
//                 strings stay compiled: STRTAB is always four-wide).
//   ENABLE_VI   0 (default) = no Vietnamese. 1 = the strings_vi.h column (D50, D60), its diacritics
//                 drawn by the narrow text path (D77) like FR/DE/ES accents.
//   ENABLE_PL   defaults to ENABLE_EU = the strings_pl.h column (D77), offered after ES.
//   ENABLE_RU   defaults to ENABLE_EU = the strings_ru.h column and the Cyrillic letters of the narrow
//                 text path (NARROW_CYRILLIC, about 19 KB), offered after PL (#81, D78).
//   ENABLE_BG   defaults to ENABLE_EU = the strings_bg.h column (#46), offered after RU; it uses the
//                 same Cyrillic letters (NARROW_CYRILLIC follows RU or BG).
// Builds: standard = CJK 0 / EU 1 / VI 0 / PL 1 / RU 1 / BG 1 (EN FR DE ES PL RU BG); "Asia" = CJK 1 /
// EU 0 / VI 1 / PL 0 / RU 0 / BG 0 (EN JA KO ZH TW VI); demo = every language, for review. EN is in every build.
//
// This lives in a real header, included before strings_i18n.h, for the same reason as
// board_config.h: PlatformIO's .ino->.cpp conversion relocates #define directives, a
// header is included verbatim by both toolchains. A feature is not a board, so it is
// kept out of board_config.h.
//
// How to turn it on:
//   - PlatformIO / CI : the "-asia" envs (esp32-c3-asia, cyd-asia) pass
//                       -D ENABLE_CJK=1 -D ENABLE_EU=0 -D ENABLE_VI=1.
//   - Arduino IDE     : add "#define ENABLE_CJK 1", "#define ENABLE_EU 0" and
//                       "#define ENABLE_VI 1" to the
//                       gitignored local override board_local.h (the same file that
//                       selects the board). Never edit this tracked file to flip them.
// An explicit build flag always wins. The local file is only consulted when neither
// ENABLE_CJK nor POCKETOBI_BOARD came from the build, so a per-env PlatformIO build is
// deterministic even on a machine that carries a board_local.h.
#if !defined(ENABLE_CJK) && !defined(POCKETOBI_BOARD) && defined(__has_include)
#  if __has_include("board_local.h")
#    include "board_local.h"
#  endif
#endif

#ifndef ENABLE_CJK
#  define ENABLE_CJK 0
#endif

#ifndef ENABLE_EU
#  define ENABLE_EU 1
#endif

#ifndef ENABLE_VI
#  define ENABLE_VI 0
#endif

// Polish (D77): the strings_pl.h column, drawn by the narrow text path. Offered with FR/DE/ES, so it
// defaults to ENABLE_EU (the standard build has it, the Asia build does not).
#ifndef ENABLE_PL
#  define ENABLE_PL ENABLE_EU
#endif

// Russian (#81, D78): offered with FR/DE/ES/PL, so it defaults to ENABLE_EU. A build without it
// carries neither its strings nor the Cyrillic glyphs: NARROW_CYRILLIC compiles the Cyrillic part of
// glyphs_narrow.h; it follows ENABLE_RU (another Cyrillic language would set it too).
#ifndef ENABLE_RU
#  define ENABLE_RU ENABLE_EU
#endif
// Bulgarian (#46): offered after RU with the same Cyrillic letters, so it defaults to ENABLE_EU too.
#ifndef ENABLE_BG
#  define ENABLE_BG ENABLE_EU
#endif
#ifndef NARROW_CYRILLIC
#  define NARROW_CYRILLIC (ENABLE_RU || ENABLE_BG)
#endif
#if (ENABLE_RU || ENABLE_BG) && !NARROW_CYRILLIC
#  error "ENABLE_RU / ENABLE_BG need NARROW_CYRILLIC=1 (the Cyrillic letters)"
#endif

// Per-language CJK flags (#35): each one compiles that language's strings and glyphs and
// offers it in Settings. They default to ENABLE_CJK, so a build that only sets ENABLE_CJK=1
// (the "-asia" envs) keeps every CJK language; set one to 0 to drop it, e.g. a Japanese-only
// image from board_local.h with "#define ENABLE_KO 0" ... "#define ENABLE_ZH_TW 0".
#ifndef ENABLE_JA
#  define ENABLE_JA ENABLE_CJK
#endif
#ifndef ENABLE_KO
#  define ENABLE_KO ENABLE_CJK
#endif
#ifndef ENABLE_ZH
#  define ENABLE_ZH ENABLE_CJK
#endif
#ifndef ENABLE_ZH_TW
#  define ENABLE_ZH_TW ENABLE_CJK
#endif
#if !ENABLE_CJK && (ENABLE_JA || ENABLE_KO || ENABLE_ZH || ENABLE_ZH_TW)
#  error "ENABLE_JA/KO/ZH/ZH_TW need ENABLE_CJK=1 (the UTF-8 renderer)"
#endif
#if ENABLE_CJK && !(ENABLE_JA || ENABLE_KO || ENABLE_ZH || ENABLE_ZH_TW)
#  error "ENABLE_CJK=1 with every CJK language off: set ENABLE_CJK=0 instead"
#endif
