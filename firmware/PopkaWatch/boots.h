// boots.h — the journal of starts (9 Dec 2026, the user: "the watch restarted by itself once — as if something runs at
// its limit"). The log (the command log) lives in memory and holds ~20 minutes: a restart wipes the very lines that
// would explain it. So each start leaves one record in flash (NVS "boots", the last 8): the wall clock, why the chip
// was reset, the battery then — and what the run before it left in RTC memory, which a crash, a watchdog and a software
// restart keep (a power cut does not: its record says "the run before: not kept"): how long it ran, the lowest internal
// memory it ever had, the least DMA memory it was seen with.
// It costs: one flash write a start (15 s after it: the clock and the battery are read by then), 12 bytes of RTC memory
// written in RAM every 10 s while the loop runs — no wake-ups, no timers, no radio (docs/popkawatch-core.md).
// The command boots — the list, the newest first. Only the 2.06 (PopkaWatch.ino).
#include <Preferences.h>
#include <esp_heap_caps.h>
#if !defined(__EMSCRIPTEN__) && __has_include(<esp_core_dump.h>)
#include <esp_core_dump.h>
#include <esp_partition.h>
#define BOOTS_CORE 1
#else
#define BOOTS_CORE 0
#endif

#define BOOTS_N 8
#define BOOTS_MAGIC 0xB0075A01u
struct BootRec {       // 16 bytes
  uint32_t t;          // the wall clock, s since 1970 (0 — not known yet)
  uint32_t prev_up_s;  // the run before: how long (0 — not kept)
  uint16_t prev_low;   // … its lowest internal memory ever, bytes / 16
  uint16_t prev_dma;   // … its least DMA memory seen, bytes / 16
  uint16_t mv;         // the battery at this start
  uint8_t reason;      // esp_reset_reason
  uint8_t usb;         // on the cable
};
static RTC_NOINIT_ATTR struct { uint32_t magic, up_s; uint16_t low, dma; } boots_rtc;
static BootRec boots_prev;  // (what the run before left: read at the start, before this run writes its own)
static bool boots_done;

static const char *boots_why(int r) {
  switch (r) {
    case ESP_RST_POWERON: return "power on";
    case ESP_RST_SW: return "software";
    case ESP_RST_PANIC: return "PANIC";
    case ESP_RST_INT_WDT: return "INT WATCHDOG";
    case ESP_RST_TASK_WDT: return "TASK WATCHDOG";
    case ESP_RST_WDT: return "WATCHDOG";
    case ESP_RST_BROWNOUT: return "BROWNOUT";
    case ESP_RST_USB: return "usb";
    case ESP_RST_DEEPSLEEP: return "deep sleep";
    default: return "other";
  }
}
static void boots_crash(bool any);
static void boots_print(const char *a) {
  if (a && !strcmp(a, "crash")) return boots_crash(true);
  Preferences p;
  if (!p.begin("boots", true)) return (void)LOG("boots: none yet\n");
  const int head = p.getUChar("i", 0), n = p.getUChar("n", 0);
  LOG("boots: %d kept (the newest first); this run — %lu s, lowest internal %u bytes\n", n, (unsigned long)(millis() / 1000),
      (unsigned)heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL));
  for (int k = 0; k < n; k++) {
    char key[4] = {'r', (char)('0' + (head + BOOTS_N - 1 - k) % BOOTS_N), 0, 0};
    BootRec r;
    if (p.getBytes(key, &r, sizeof r) != sizeof r) continue;
    char when[24] = "clock not set";
    const time_t t = r.t;
    struct tm tmv;
    if (r.t) localtime_r(&t, &tmv), strftime(when, sizeof when, "%d %b %H:%M:%S", &tmv);
    if (r.prev_up_s)
      LOG("boots: %s — %s, battery %u mV%s; the run before: %lu s, lowest internal %u bytes, least DMA %u\n", when, boots_why(r.reason),
          r.mv, r.usb ? " (cable)" : "", (unsigned long)r.prev_up_s, r.prev_low * 16u, r.prev_dma * 16u);
    else
      LOG("boots: %s — %s, battery %u mV%s; the run before: not kept (the power was cut)\n", when, boots_why(r.reason), r.mv, r.usb ? " (cable)" : "");
  }
  p.end();
}
// After a crash: what the core dump in flash says — the task, where, why — into the log, so it reaches the phone with
// the developer's text (9 Dec 2026: the watch worn away from the cable; before, only the cable read it). IDF's
// esp_core_dump_get_summary answers ESP_FAIL on this core's dumps (image check OK), so the ELF is read here as on the Mac:
// the notes ESP_PANIC_DETAILS (an abort's text), ESP_EXTRA_INFO (the crashed task, EXCCAUSE, EXCVADDR, EPC1…), CORE (each
// task's registers: its pc), the task's name from its TCB. The addresses: xtensa-esp32s3-elf-addr2line -pfiaC -e
// <the build's PopkaWatch.ino.elf>
static uint32_t bc_u32(const uint8_t *p) { uint32_t v; memcpy(&v, p, 4); return v; }
static void boots_crash(bool any = false) {  // (any — the command boots crash: whatever the flash holds)
#if BOOTS_CORE
  const esp_reset_reason_t r = esp_reset_reason();
  if (!any && r != ESP_RST_PANIC && r != ESP_RST_INT_WDT && r != ESP_RST_TASK_WDT && r != ESP_RST_WDT) return;
  const esp_partition_t *pt = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_COREDUMP, nullptr);
  uint32_t size = 0;
  if (!pt || esp_partition_read(pt, 0, &size, 4) != ESP_OK || size < 128 || size > pt->size) return (void)LOG("crash: no core dump in flash\n");
  uint8_t *d = (uint8_t *)heap_caps_malloc(size, MALLOC_CAP_SPIRAM);
  if (!d) return;
  if (esp_partition_read(pt, 0, d, size) != ESP_OK) return heap_caps_free(d);
  int e = -1;
  for (int k = 0; k < 64; k++)
    if (!memcmp(d + k, "\x7f" "ELF", 4)) { e = k; break; }
  const uint8_t *elf = d + (e < 0 ? 0 : e), *end = d + size;
  if (e < 0) return (void)LOG("crash: the core dump is not an ELF\n"), heap_caps_free(d);
  const uint32_t phoff = bc_u32(elf + 28);
  uint16_t phnum;
  memcpy(&phnum, elf + 44, 2);
  auto mem = [&](uint32_t a, uint32_t n) -> const uint8_t * {  // (a task's memory, from the load segments)
    for (int i = 0; i < phnum; i++) {
      const uint8_t *ph = elf + phoff + 32 * i;
      if (ph + 32 > end || bc_u32(ph) != 1) continue;
      const uint32_t off = bc_u32(ph + 4), va = bc_u32(ph + 8), fs = bc_u32(ph + 16);
      if (va <= a && a + n <= va + fs && elf + off + fs <= end) return elf + off + (a - va);
    }
    return nullptr;
  };
  char panic[160] = "", sha[9] = "";
  uint32_t tcb = 0, cause = 0xFFFFFFFF, vaddr = 0, epc1 = 0, pc = 0;
  uint32_t pids[32], pcs[32];  // (the tasks' notes come before the crash's: matched after)
  int tn = 0;
  for (int i = 0; i < phnum; i++) {
    const uint8_t *ph = elf + phoff + 32 * i;
    if (ph + 32 > end || bc_u32(ph) != 4) continue;
    const uint8_t *q = elf + bc_u32(ph + 4), *qe = q + bc_u32(ph + 16);
    if (qe > end) continue;
    while (q + 12 <= qe) {
      const uint32_t nsz = bc_u32(q), dsz = bc_u32(q + 4), typ = bc_u32(q + 8);
      const char *nm = (const char *)q + 12;
      const uint8_t *desc = q + 12 + ((nsz + 3) & ~3u);
      if (desc + dsz > qe) break;
      if (!strncmp(nm, "ESP_PANIC_DETAILS", nsz)) snprintf(panic, sizeof panic, "%.*s", (int)min<uint32_t>(dsz, sizeof panic - 1), (const char *)desc);
      else if (!strncmp(nm, "ESP_EXTRA_INFO", nsz) && dsz >= 4) {
        tcb = bc_u32(desc);
        for (uint32_t k = 4; k + 8 <= dsz; k += 8) {
          const uint32_t id = bc_u32(desc + k), v = bc_u32(desc + k + 4);
          if (id == 0xe8) cause = v; else if (id == 0xee) vaddr = v; else if (id == 0xb1) epc1 = v;
        }
      } else if (!strncmp(nm, "ESP_CORE_DUMP_INFO", nsz) && dsz >= 12) snprintf(sha, sizeof sha, "%.8s", (const char *)desc + 4);
      else if (!strncmp(nm, "CORE", nsz) && typ == 1 && dsz >= 76 && tn < 32) pids[tn] = bc_u32(desc + 24), pcs[tn++] = bc_u32(desc + 72);
      q = desc + ((dsz + 3) & ~3u);
    }
  }
  for (int k = 0; k < tn; k++)
    if (pids[k] == tcb) pc = pcs[k];
  char task[17] = "?";
  if (const uint8_t *t = tcb ? mem(tcb + 0x34, 16) : nullptr) snprintf(task, sizeof task, "%.16s", (const char *)t);
  const char *why = panic[0] ? "abort" : cause == 0x40 ? "debug exception" : cause == 0x41 ? "interrupt watchdog, core 0"
                  : cause == 0x42 ? "interrupt watchdog, core 1" : cause == 0x43 ? "cache error" : cause == 28 ? "load from a bad address"
                  : cause == 29 ? "store to a bad address" : cause == 0 ? "illegal instruction" : cause == 9 ? "unaligned access"
                  : cause == 6 ? "divide by zero" : "exception";
  LOG("crash: %s (cause %ld, address %08lx) in the task %s at %08lx (epc1 %08lx)%s%s; elf %s\n", why, (long)(int32_t)cause,
      (unsigned long)vaddr, task, (unsigned long)pc, (unsigned long)epc1, panic[0] ? " — " : "", panic, sha[0] ? sha : "?");
  heap_caps_free(d);
#endif
}
static void boots_begin() {
  boots_crash();
  if (boots_rtc.magic == BOOTS_MAGIC && esp_reset_reason() != ESP_RST_POWERON)
    boots_prev.prev_up_s = boots_rtc.up_s, boots_prev.prev_low = boots_rtc.low, boots_prev.prev_dma = boots_rtc.dma;
  boots_rtc.magic = BOOTS_MAGIC, boots_rtc.up_s = 0, boots_rtc.low = boots_rtc.dma = 0xFFFF;
  halo_command("boots", boots_print);
}
static void boots_tick() {  // loop(): RAM only, but for the one write 15 s after the start
  static uint32_t at;
  const uint32_t ms = millis();
  if (ms - at < 10000) return;
  at = ms;
  const size_t low = heap_caps_get_minimum_free_size(MALLOC_CAP_INTERNAL) / 16, dma = heap_caps_get_free_size(MALLOC_CAP_DMA) / 16;
  boots_rtc.up_s = ms / 1000, boots_rtc.low = low > 0xFFFF ? 0xFFFF : low;
  if (dma < boots_rtc.dma) boots_rtc.dma = dma;
  if (boots_done || ms < 15000) return;
  boots_done = true;
  const HaloBattery b = halo_battery();
  const time_t now = time(nullptr);
  BootRec r = boots_prev;
  r.t = now > 1735689600 ? (uint32_t)now : 0, r.reason = (uint8_t)esp_reset_reason(), r.mv = b.ok ? b.mv : 0, r.usb = b.ok && b.usb;
  Preferences p;
  if (!p.begin("boots", false)) return;
  const int head = p.getUChar("i", 0) % BOOTS_N, n = p.getUChar("n", 0);
  char key[4] = {'r', (char)('0' + head), 0, 0};
  p.putBytes(key, &r, sizeof r), p.putUChar("i", (head + 1) % BOOTS_N), p.putUChar("n", n < BOOTS_N ? n + 1 : BOOTS_N);
  p.end();
  LOG("boots: this start — %s, battery %u mV\n", boots_why(r.reason), r.mv);
}
