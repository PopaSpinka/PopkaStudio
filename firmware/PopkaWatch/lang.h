// lang.h — the language of the words on the screen (14 Dec 2026, the user: "let the gallery, the weather, the date and
// every other word be in Russian, or in English, even a mix"). The studio: System → Language — the project's (EN or
// RU); a layer's own Language (Project / EN / RU) — that layer's words. A word belongs to the kind of layer that draws
// it (FL_* in face.h); the words no layer owns (the gallery's top line, the notifications, the system's screens) — to
// LANG_SYS, the project's language.
//
// In code: TR(FL_DATE, "MONDAY", "ПОНЕДЕЛЬНИК") — the English or the Russian by that kind's language. A firmware with
// no Russian at all (FN_LANG 0, config.h) keeps only the English (the Russian words are not even in flash), and its
// fonts have no Cyrillic letters (studio.py: cyrillic()). The Russian letters come from Nunito (+else=Nunito.ttf:W —
// Google Sans Flex has none); a Russian word must fit where the English one stood: a shorter word if it does not.
//
// The editor's page has both always: studio_lang() (engine/studio_api.h) sets the bits as the project has them.
#pragma once
#ifndef FN_LANG
#define FN_LANG 0
#endif

#define LANG_SYS 127  // the words of no layer: the project's own language

#if defined(__EMSCRIPTEN__)
static uint8_t lang_ru_bits[16];  // a bit a kind of layer: its words in Russian (the page: studio_lang)
#define HAS_LANG 1
#elif FN_LANG
static const uint8_t lang_ru_bits[16] = FN_LANG_RU;  // (studio.py: a bit a kind; bit 127 — the project's own)
#define HAS_LANG 1
#else
#define HAS_LANG 0
#endif

#if HAS_LANG
static inline bool lang_ru(int kind) { return (lang_ru_bits[(kind >> 3) & 15] >> (kind & 7)) & 1; }
#else
static inline bool lang_ru(int) { return false; }
#endif
// The word in the language of that kind of layer
#if HAS_LANG
#define TR(kind, en, ru) (lang_ru(kind) ? (ru) : (en))
#else
#define TR(kind, en, ru) (en)
#endif
// The same for a word of no layer (the project's language)
#define TRS(en, ru) TR(LANG_SYS, en, ru)

// ---------- Shared Russian words: the days and the months (the English ones stay where they were: face.h, widgets.h)
// Short: two letters a day (ПН, ВТ…), three a month in a date's case («28 АВГ», «1 МАЯ»); full: the day, the month in a
// date («28 АВГУСТА») and alone («АВГУСТ»). Capitals; lang_title() makes «Пятница» of «ПЯТНИЦА». A Russian date is day
// first: «ПТ, 28 АВГ»
static const char *const RU_WD2[7] = {"ВС", "ПН", "ВТ", "СР", "ЧТ", "ПТ", "СБ"};
static const char *const RU_WD_FULL[7] = {"ВОСКРЕСЕНЬЕ", "ПОНЕДЕЛЬНИК", "ВТОРНИК", "СРЕДА", "ЧЕТВЕРГ", "ПЯТНИЦА",
                                          "СУББОТА"};
static const char *const RU_MON3[12] = {"ЯНВ", "ФЕВ", "МАР", "АПР", "МАЯ", "ИЮН", "ИЮЛ", "АВГ", "СЕН", "ОКТ", "НОЯ", "ДЕК"};
static const char *const RU_MON_DATE[12] = {"ЯНВАРЯ", "ФЕВРАЛЯ", "МАРТА", "АПРЕЛЯ", "МАЯ", "ИЮНЯ", "ИЮЛЯ", "АВГУСТА",
                                            "СЕНТЯБРЯ", "ОКТЯБРЯ", "НОЯБРЯ", "ДЕКАБРЯ"};
static const char *const RU_MON_FULL[12] = {"ЯНВАРЬ", "ФЕВРАЛЬ", "МАРТ", "АПРЕЛЬ", "МАЙ", "ИЮНЬ", "ИЮЛЬ", "АВГУСТ",
                                            "СЕНТЯБРЬ", "ОКТЯБРЬ", "НОЯБРЬ", "ДЕКАБРЬ"};

// Capitals of a UTF-8 line in place, Latin and Cyrillic (а–я → А–Я, ё → Ё; toupper() leaves Cyrillic as it is)
static inline void lang_upper(char *s) {
  for (uint8_t *p = (uint8_t *)s; *p; p++) {
    if (*p >= 'a' && *p <= 'z') *p -= 32;
    else if (p[0] == 0xD0 && p[1] >= 0xB0 && p[1] <= 0xBF) p[1] -= 0x20, p++;                 // а–п
    else if (p[0] == 0xD1 && p[1] >= 0x80 && p[1] <= 0x8F) p[0] = 0xD0, p[1] += 0x20, p++;   // р–я
    else if (p[0] == 0xD1 && p[1] == 0x91) p[0] = 0xD0, p[1] = 0x81, p++;                     // ё
    else if (*p >= 0xC0 && p[1]) p++;  // (another two-byte letter: as it is)
  }
}
// Small letters of a UTF-8 line in place, Latin and Cyrillic
static inline void lang_lower(char *s) {
  for (uint8_t *p = (uint8_t *)s; *p; p++) {
    if (*p >= 'A' && *p <= 'Z') *p += 32;
    else if (p[0] == 0xD0 && p[1] >= 0x90 && p[1] <= 0x9F) p[1] += 0x20, p++;                 // А–П
    else if (p[0] == 0xD0 && p[1] >= 0xA0 && p[1] <= 0xAF) p[0] = 0xD1, p[1] -= 0x20, p++;   // Р–Я
    else if (p[0] == 0xD0 && p[1] == 0x81) p[0] = 0xD1, p[1] = 0x91, p++;                     // Ё
    else if (*p >= 0xC0 && p[1]) p++;
  }
}
// «Пятница» of «ПЯТНИЦА»: the first letter as it is, the rest small
static inline void lang_title(char *s) {
  if (!*s) return;
  lang_lower(s + ((uint8_t)*s >= 0xC0 ? 2 : 1));
}

// 6233 → "6,233" (English) or "6 233" (Russian: a space between the thousands); o holds 16
static inline void lang_group(char *o, uint32_t n, bool ru) {
  char s[12];
  const int len = snprintf(s, sizeof(s), "%lu", (unsigned long)n);
  for (int i = 0; i < len; i++) {
    *o++ = s[i];
    if ((len - 1 - i) % 3 == 0 && i < len - 1) *o++ = ru ? ' ' : ',';
  }
  *o = 0;
}
// "4.08 V" → "4,08 V": Russian writes its fractions with a comma (only a point between two digits changes)
static inline void lang_comma(char *s) {
  for (char *p = s; *p; p++)
    if (*p == '.' && p > s && p[-1] >= '0' && p[-1] <= '9' && p[1] >= '0' && p[1] <= '9') *p = ',';
}
