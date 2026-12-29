// hello.h — who this board is, for the editor (studio.py: BoardWatch, LiveLink; docs/board-detect.md, step 1):
//   hello  → POPKA 1 board=amoled175 fw=1.1.1 project=project-1 rev=57 loaded=2026-11-06T12:03 live=1
// The board's model, PopkaStudio's version that made this firmware, the project it was made from and that project's
// revision, when it was loaded, and that it has Live. The editor asks once when the board appears (no reset: the port
// is opened with DTR=1, RTS=0) — an answer: ours; "unknown command: hello" — ours but older; silence — other firmware.
// Plugged into USB the board never truly sleeps (Halo "pretends", docs/halo.md), so it always answers.
#pragma once

// The values come from config.h (studio.py writes them at a Load); the folder's own default firmware has none — its
// board is the one it was built for (halo_board.h). Before 18 Nov 2026 every such firmware said "amoled175", whatever
// board it ran on: studio.py doesn't take the board of a "fw=dev" answer as a fact.
#ifndef POPKA_BOARD
#if defined(HALO_BOARD_WT32SC01P)
#define POPKA_BOARD "wt32sc01p"
#elif defined(HALO_BOARD_LCD4B)
#define POPKA_BOARD "lcd4b"
#elif defined(HALO_BOARD_GUITION4848)
#define POPKA_BOARD "guition4848"
#elif defined(HALO_BOARD_AMOLED175G)
#define POPKA_BOARD "amoled175g"
#elif defined(HALO_BOARD_AMOLED206)
#define POPKA_BOARD "amoled206"
#elif defined(HALO_BOARD_C6LCD147)
#define POPKA_BOARD "c6lcd147"
#elif defined(HALO_BOARD_AMOLED18)
#define POPKA_BOARD "amoled18"
#elif defined(HALO_BOARD_RP2350_AMOLED18)
#define POPKA_BOARD "rpamoled18"
#elif defined(HALO_BOARD_AMOLED143C)
#define POPKA_BOARD "amoled143c"
#elif defined(HALO_BOARD_LCD183)
#define POPKA_BOARD "lcd183"
#elif defined(HALO_BOARD_LCD185B)
#define POPKA_BOARD "lcd185b"
#elif defined(HALO_BOARD_S3GEEK)
#define POPKA_BOARD "s3geek"
#elif CONFIG_IDF_TARGET_ESP32P4
#define POPKA_BOARD "p4lcd7"
#else
#define POPKA_BOARD "amoled175"
#endif
#endif
#ifndef POPKA_VERSION
#define POPKA_VERSION "dev"
#endif
#ifndef POPKA_PROJECT
#define POPKA_PROJECT "-"
#endif
#ifndef POPKA_REV
#define POPKA_REV 0
#endif
#ifndef POPKA_LOADED
#define POPKA_LOADED "-"
#endif

// The answer itself — also over Wi-Fi (ota.h: the studio asks who is on the network)
static void hello_line(char *out, size_t n) {
  const int k = snprintf(out, n, "POPKA 1 board=%s fw=%s project=%s rev=%d loaded=%s live=1", POPKA_BOARD, POPKA_VERSION,
                         POPKA_PROJECT, (int)POPKA_REV, POPKA_LOADED);
#if HAS_SHADE && (defined(HALO_WATCH) || defined(HALO_WATCH_WIDE) || defined(HALO_ROUND))
  if (qs_edited && k > 0 && k < (int)n) snprintf(out + k, n - k, " qsedit=1");  // (its panel edited on it: shade_watch.h)
#else
  (void)k;
#endif
}

static void hello_build() {
  halo_command("hello", [](const char *) {
    char line[160];
    hello_line(line, sizeof line);
    Serial.println(line);
  });
}
