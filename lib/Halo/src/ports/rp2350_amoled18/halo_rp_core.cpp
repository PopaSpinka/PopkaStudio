// The RP2350 board's core of Halo: the sketch's task, the log, commands from the port, the trace, the command sys, a crash's
// note and the watchdog. What it says and how is the ESP32 boards' (ports/esp32_common/halo_core.cpp): the studio and
// tools/*.py read every board alike.
//
// The log goes into a ring in memory (the command log) and from there to the port, a whole line at a time, only as much
// as the port takes at once: nobody drawing a frame ever waits for USB.
//
// A crash (a hard fault, a hang) is written into registers that a restart keeps: what it was, where, at which step of the
// start. Two in a row — the next start goes without the screen and the touch: the port works, a fixed firmware loads.
#if defined(HALO_BOARD_RP2350_AMOLED18) && !defined(__EMSCRIPTEN__)  // this board's port: other boards build their own
#define HALO_RP_CORE 1  // (setup and loop here are the core's: esp/esp_timer.h)
#include "halo_rp.h"

#include <hardware/structs/qmi.h>
#include <hardware/structs/scb.h>
#include <hardware/watchdog.h>
#include <pico/platform.h>

volatile bool halo_quiet = false;

// ---------- __thread: a block a core ----------
// What is __thread in Halo is only the band a core draws (hb), and each core draws in one task, pinned to it — so its
// "thread" is the core. The Arduino core's linker script gives the SDK's own version of this no blocks (the link fails:
// __tls0_base), and this one is short: it runs at every use of hb. By the ABI it may change r0 and ip alone
#define TLS_BLOCK 128  // the pointer's own 8 bytes, then the variables
static uint8_t __attribute__((aligned(8), used)) tls_blocks[2][TLS_BLOCK];
extern "C" char __tdata_end, __tls_end;
extern "C" void __attribute__((naked)) __not_in_flash_func(__aeabi_read_tp)() {
  pico_default_asm_volatile(
      "mov.w ip, #0xd0000000\n"  // SIO: CPUID
      "ldr.w ip, [ip]\n"
      "movw r0, #:lower16:%c0\n"
      "movt r0, #:upper16:%c0\n"
      "add.w r0, r0, ip, lsl #7\n"
      "bx lr\n"
      : : "i"(tls_blocks));
}

// The variables with a first value: each core's block gets them before anything of ours runs. Where their template begins
// the linker script does not say — so one of them is known by its value, and by its place in a block the rest is
static __thread uint32_t tls_mark[2] = {0x48414C4F, 0x52503233};
static bool tls_ok;
static void tls_begin() {
  uint8_t *const tp = tls_blocks[get_core_num()];
  const int at = (uint8_t *)tls_mark - tp - 8;  // (its place among the variables)
  const uint32_t want[2] = {0x48414C4F, 0x52503233};
  for (const char *p = &__tdata_end - 8; p > &__tdata_end - TLS_BLOCK; p -= 4)
    if (!memcmp(p, want, 8)) {
      const char *first = p - at;
      if (&__tls_end - first > TLS_BLOCK - 8) return;
      for (auto &b : tls_blocks) memcpy(b + 8, first, &__tdata_end - first);
      tls_ok = true;
      return;
    }
}

// ---------- The sketch's setup() and loop(): a task of their own ----------
extern void halo_sketch_setup() __attribute__((weak));
extern void halo_sketch_loop() __attribute__((weak));
static TaskHandle_t loop_task;

static void cycles_on() {  // this core's cycle counter (esp_cpu_get_cycle_count)
  *(volatile uint32_t *)0xE000EDFC |= 1u << 24;  // DEMCR.TRCENA
  *(volatile uint32_t *)0xE0001004 = 0;          // DWT_CYCCNT
  *(volatile uint32_t *)0xE0001000 |= 1;         // DWT_CTRL.CYCCNTENA
}

static bool count_start();
static void *spare;  // held while the sketch makes its layers, let go in hc_begin: with no memory left at all the log cannot
                     // even say so (printf takes some for a number with a point, and without it the board crashes)
static void sketch_task(void *) {
  cycles_on();
  hc_flash_clock();
  if (count_start()) {  // (it crashes before its screen starts, again and again: the port stays, a fixed firmware loads)
    hc_begin("halo");
    LOG("boot: the sketch is not run: it crashes before it gets going (out of memory?)\n");
    for (;;) hc_loop(), delay(5);
  }
  spare = malloc(4096);
  if (halo_sketch_setup) halo_sketch_setup();
  for (;;)
    if (halo_sketch_loop) halo_sketch_loop();
    else delay(1000);
}

void setup() {  // (the core's task on core 0)
  tls_begin();
  cycles_on();
  for (int c = 0; c < 2; c++)  // (an idle task a core: sys tells each core's load by it)
    if (TaskHandle_t h = xTaskGetIdleTaskHandleForCore(c)) vTaskCoreAffinitySet(h, 1u << c);
  xTaskCreatePinnedToCore(sketch_task, "loop", 8192, nullptr, 1, &loop_task, 1);
  vTaskDelete(nullptr);
}
void loop() {}

uint32_t ulTaskGetIdleRunTimeCounterForCore(BaseType_t core) {
  TaskStatus_t st;
  TaskHandle_t h = xTaskGetIdleTaskHandleForCore(core);
  if (!h) return 0;
  vTaskGetInfo(h, &st, pdFALSE, eReady);
  return st.ulRunTimeCounter;
}

// ---------- The flash's clock ----------
// The boot ROM reads the flash at a third of the CPU's clock — 50 MHz, right for any chip. This one (W25Q128JV, quad
// reads to 104 MHz and more) runs at half of it, 75: code and fonts miss the 16 KB cache all the time, and a gallery's
// fling lost 5 % of its frames before, 1 % now (measured on the board). A write to the flash brings the ROM's setting back:
// asked again after each (halo_rp_prefs.cpp), and after a sleep
void __no_inline_not_in_flash_func(hc_flash_clock)() {
  const uint32_t div = (clock_get_hz(clk_sys) + 79999999) / 80000000;
  rp2040.idleOtherCore();
  const uint32_t irq = save_and_disable_interrupts();
  hw_write_masked(&qmi_hw->m[0].timing, div << QMI_M0_TIMING_CLKDIV_LSB | div << QMI_M0_TIMING_RXDELAY_LSB,
                  QMI_M0_TIMING_CLKDIV_BITS | QMI_M0_TIMING_RXDELAY_BITS);
  restore_interrupts(irq);
  rp2040.resumeOtherCore();
}

// ---------- Memory ----------
static size_t heap_low = SIZE_MAX;
size_t heap_caps_get_free_size(uint32_t caps) {
  if (caps & MALLOC_CAP_SPIRAM) return 0;
  const size_t n = rp2040.getFreeHeap();
  if (n < heap_low) heap_low = n;
  return n;
}
size_t heap_caps_get_total_size(uint32_t caps) {
  return caps & MALLOC_CAP_SPIRAM ? 0 : SRAM_END - SRAM_BASE;  // (all of the chip's memory: the program's own part too)
}
size_t heap_caps_get_minimum_free_size(uint32_t caps) {
  heap_caps_get_free_size(caps);
  return caps & MALLOC_CAP_SPIRAM ? 0 : heap_low;
}
size_t heap_caps_get_largest_free_block(uint32_t caps) {  // (newlib does not tell: tried, 1 KB steps)
  size_t lo = 0, hi = heap_caps_get_free_size(caps) / 1024 + 1;
  while (hi - lo > 1) {
    const size_t mid = (lo + hi) / 2;
    void *p = malloc(mid * 1024);
    if (p) free(p), lo = mid;
    else hi = mid;
  }
  return lo * 1024;
}

// ---------- A restart, a crash, the start's steps ----------
// In the watchdog's scratch registers 0..3: every restart but a power cut keeps them (memory does not — the Arduino core's
// own first stage runs before us and uses it). 0 — the magic, the crashes in a row, the step; 1 — what ended the run (KEEP_*,
// the core, the fault's status); 2, 3 — where: pc, lr
#define KEEP_MAGIC 0x4852
enum : uint32_t { KEEP_FAULT = 1u << 31, KEEP_SOFT = 1u << 30, KEEP_CORE1 = 1u << 29, KEEP_CFSR = 0x03FFFFFF };
static uint8_t start_stage, crashes;
static void __not_in_flash_func(keep_state)() {
  watchdog_hw->scratch[0] = (uint32_t)KEEP_MAGIC << 16 | crashes << 8 | start_stage;
}
enum { STAGE_RUNNING = 7, STAGE_SKETCH };
static const char *const STAGES[] = {"core", "display bus", "display panel", "display dma", "touch", "tasks", "first frame", "running",
                                     "the sketch's setup"};
static uint32_t boot_ms;
static bool safe, wd_on, no_frames;
static struct {
  uint32_t why, pc, lr;
  const char *stage;
  bool fault, hung;
} last;  // how the run before this one ended
static volatile uint32_t frame_ms;  // the frame task was alive then

// The first thing of a start: the run before, and a crash counted — not in hc_begin, which the sketch reaches only after it
// has made its layers: running out of memory there was never counted, and the board restarted for good. true — do not run
// the sketch at all: two crashes in a row before hc_begin, or four of any kind (without its screen it crashes too)
static bool count_start() {
  const uint32_t s0 = watchdog_hw->scratch[0];
  const bool known = s0 >> 16 == KEEP_MAGIC;
  const int at = known ? min<int>(s0 & 15, STAGE_SKETCH) : 0;
  last.why = watchdog_hw->scratch[1], last.pc = watchdog_hw->scratch[2], last.lr = watchdog_hw->scratch[3], last.stage = STAGES[at];
  last.fault = known && (last.why & KEEP_FAULT);
  last.hung = known && !last.fault && !(last.why & KEEP_SOFT) && watchdog_enable_caused_reboot();
  crashes = last.fault || last.hung ? (s0 >> 8 & 0xFF) + 1 : 0;
  watchdog_hw->scratch[1] = 0;
  start_stage = STAGE_SKETCH, keep_state();
  return crashes >= (at == STAGE_SKETCH ? 2 : 4);
}

void esp_restart() {
  watchdog_hw->scratch[1] = KEEP_SOFT;
  watchdog_reboot(0, 0, 0);
  for (;;) tight_loop_contents();
}

extern "C" void __not_in_flash_func(halo_rp_fault)(const uint32_t *sp) {  // the frame the fault pushed: r0-r3, r12, lr, pc, psr
  watchdog_hw->scratch[1] = KEEP_FAULT | (get_core_num() ? KEEP_CORE1 : 0) | (scb_hw->cfsr & KEEP_CFSR);
  watchdog_hw->scratch[2] = sp[6], watchdog_hw->scratch[3] = sp[5];
  watchdog_hw->ctrl = WATCHDOG_CTRL_TRIGGER_BITS;
  for (;;) tight_loop_contents();
}
extern "C" void __attribute__((naked)) __not_in_flash_func(isr_hardfault)() {
  pico_default_asm_volatile(
      "tst lr, #4\n"
      "ite eq\n"
      "mrseq r0, msp\n"
      "mrsne r0, psp\n"
      "b halo_rp_fault\n");
}

#define WD_MS 8000
void hc_watchdog(bool on) {
  if (!wd_on) return;
  if (on) watchdog_enable(WD_MS, true);
  else watchdog_disable();
}
void hc_alive() {
  frame_ms = millis();
}
void hc_stage(int s) {
  start_stage = s, keep_state();
  if (wd_on) watchdog_update();
}
void hc_boot_done() {
  frame_ms = millis();
}
void hc_no_frames() {  // the display did not start: nothing else is wrong — the port and the log stay, no frames to wait for
  no_frames = true;
}
bool hc_safe_mode() {
  return safe;
}

// ---------- The port ----------
void halo_serial_binary(bool on) {
  if (!on) Serial.flush();
  halo_quiet = on;
}

// n bytes, as the computer takes them; false — it takes none for 3 s
bool hc_serial_all(const uint8_t *p, size_t n) {
  int dry = 0;
  for (uint32_t last = millis(); n;) {
    const int room = Serial.availableForWrite();
    const size_t k = room > 0 ? Serial.write(p, min<size_t>(n, room)) : 0;
    p += k, n -= k;
    if (wd_on) watchdog_update();
    if (k) last = millis(), dry = 0;
    else if (millis() - last > 3000) return false;
    else if (++dry < 40) delayMicroseconds(25);  // (its FIFO is 256 bytes: a tick's wait for each made 70 KB/s)
    else delay(1);
  }
  return true;
}

// ---------- The log ----------
#define LOG_SIZE 8192
static char log_ring[LOG_SIZE];
static uint32_t log_total, log_sent;  // bytes ever written; … gone to the port
static portMUX_TYPE log_mux = portMUX_INITIALIZER_UNLOCKED;

static uint32_t log_copy(uint32_t from, char *out, uint32_t n) {  // from — a log_total count; n bytes at most
  portENTER_CRITICAL(&log_mux);
  const uint32_t k = min(n, log_total - from);
  for (uint32_t i = 0; i < k; i++) out[i] = log_ring[(from + i) % LOG_SIZE];
  portEXIT_CRITICAL(&log_mux);
  return k;
}

static void log_pump(int wait_ms) {  // the loop task: whole lines to the port, without their times
  if (halo_quiet) return;
  if (!Serial) return (void)(log_sent = log_total);  // (nobody listens)
  static char line[208];
  while (log_sent != log_total) {
    if (log_total - log_sent > LOG_SIZE) log_sent = log_total - LOG_SIZE;
    const uint32_t k = log_copy(log_sent, line, sizeof(line));
    const char *nl = (const char *)memchr(line, '\n', k);
    const int n = nl ? nl - line + 1 : k;
    const char *text = line;
    if (n > 10 && line[0] == '[')
      if (const char *end = (const char *)memchr(line, ']', 14)) text = end + 2;
    const int len = n - (text - line);
    for (; Serial.availableForWrite() < len; wait_ms--) {
      if (wait_ms <= 0) return;
      delay(1);
    }
    Serial.write((const uint8_t *)text, len);
    log_sent += n;
  }
}

void halo_logf(const char *fmt, ...) {
  char line[192];
  const int n = snprintf(line, sizeof(line), "[%7.1f] ", millis() / 1000.0f);
  va_list ap;
  va_start(ap, fmt);
  vsnprintf(line + n, sizeof(line) - n, fmt, ap);
  va_end(ap);
  const size_t len = strlen(line);
  if (len == sizeof(line) - 1) line[len - 1] = '\n';  // (cut: still a line)
  portENTER_CRITICAL(&log_mux);
  for (size_t i = 0; i < len; i++) log_ring[log_total++ % LOG_SIZE] = line[i];
  portEXIT_CRITICAL(&log_mux);
  if (loop_task && xTaskGetCurrentTaskHandle() == loop_task) log_pump(20);  // (in order with what the sketch prints itself)
}

int halo_log_tail(char *out, int n) {
  if (!out || n < 2) return 0;
  const uint32_t have = min<uint32_t>(log_total, LOG_SIZE), k = min<uint32_t>(have, n - 1);
  const uint32_t got = log_copy(log_total - k, out, k);
  return out[got] = 0, (int)got;
}

static void print_log(const char *) {
  halo_serial_binary(true);
  Serial.println("--- log ---");
  char b[128];
  const uint32_t end = log_total;
  for (uint32_t at = end > LOG_SIZE ? end - LOG_SIZE : 0; at != end;) {
    const uint32_t k = log_copy(at, b, min<uint32_t>(sizeof(b), end - at));
    if (!k || !hc_serial_all((const uint8_t *)b, k)) break;
    at += k;
  }
  Serial.println("--- end ---");
  halo_serial_binary(false);
}

// ---------- Commands ----------
struct Command {
  const char *name;
  void (*fn)(const char *args);
};
#define HC_COMMANDS 96
static Command commands[HC_COMMANDS];
static int command_count;

void halo_command(const char *name, void (*fn)(const char *args)) {
  for (int i = 0; i < command_count; i++)
    if (!strcmp(commands[i].name, name)) return (void)(commands[i].fn = fn);
  if (command_count < HC_COMMANDS) commands[command_count++] = {name, fn};
  else LOG("halo: no room for the command %s (HC_COMMANDS)\n", name);
}

static void run_command(char *line) {
  char *args = strchr(line, ' ');
  if (args) *args++ = 0;
  if (!*line) return;
  for (int i = 0; i < command_count; i++)
    if (!strcmp(line, commands[i].name)) {
      const uint32_t t0 = trace_now();
      commands[i].fn(args ? args : "");
      trace_span(TR_CMD, t0, i);
      return;
    }
  Serial.printf("unknown command: %s (help — the list)\n", line);
}

static void trace_tick();
static void trace_setup();

void hc_loop() {
  static char line[192];
  static size_t len;
  while (Serial.available()) {
    const int ch = Serial.read();
    if (ch < 0) break;
    if (ch != '\n' && ch != '\r') {
      if (len < sizeof(line) - 1) line[len++] = ch;
      continue;
    }
    line[len] = 0, len = 0;
    run_command(line);
  }
  log_pump(0);
  trace_tick();
  const uint32_t now = millis();
  static uint32_t heap_at;
  if (now - heap_at >= 1000) heap_at = now, heap_caps_get_free_size(MALLOC_CAP_DEFAULT);  // (its lowest: sys)
  if (wd_on && (safe || no_frames || now - frame_ms < 5000)) watchdog_update();
  if (!safe && start_stage != STAGE_RUNNING && now - boot_ms > 5000) crashes = 0, hc_stage(STAGE_RUNNING);  // 5 s without a crash
}

void hc_begin(const char *name) {
  free(spare), spare = nullptr;
  Serial.begin(115200);
  delay(300);
  LOG("%s start\n", name);
  if (last.fault)
    LOG("boot: after a crash at stage «%s»: pc %08lx lr %08lx cfsr %08lx core %d, %d in a row\n", last.stage, (unsigned long)last.pc,
        (unsigned long)last.lr, (unsigned long)(last.why & KEEP_CFSR), last.why & KEEP_CORE1 ? 1 : 0, crashes);
  else if (last.hung) LOG("boot: after a hang at stage «%s» (the watchdog), %d in a row\n", last.stage, crashes);
  safe = crashes >= 2;
  if (!tls_ok) safe = true, LOG("boot: the __thread data does not fit its block (TLS_BLOCK)\n");
  if (safe) LOG("boot: SAFE MODE — no display, touch or frames; flash a fixed firmware (log — this message)\n");
  boot_ms = frame_ms = millis();
  wd_on = true;
  watchdog_enable(WD_MS, true);
  hc_stage(0);
  halo_command("log", print_log);
  halo_command("help", [](const char *) {
    Serial.print("commands:");
    for (int i = 0; i < command_count; i++) Serial.printf(" %s", commands[i].name);
    Serial.println();
  });
  halo_command("restart", [](const char *) { LOG("restart: by hand\n"), delay(50), esp_restart(); });
  trace_setup();
}

// The sketch has no memory even for its layers: nothing can be shown, and a write through a null pointer goes nowhere here (the
// boot ROM is at 0) — it would not even crash. The start ends here, with the port and the reason in the log
void esprp_no_memory(const char *what) {
  hc_begin("halo");
  hc_no_frames();
  LOG("boot: no memory for %s: the project is too big for this board, take some screens out\n", what);
  for (;;) hc_loop(), delay(5);
}

// ---------- The trace (its format — the ESP32 boards': tools/trace.py) ----------
volatile bool halo_trace_on = false;
struct TraceRec {
  uint32_t t;
  uint16_t a, m;  // the length or a value; the kind (6 bits) | the core << 6 | b << 7
};
#define HOT_N 256    // a core's own ring, written with its interrupts off
#define ARCH_N 2048  // all of them, moved there once a frame (memory for both is taken by trace on)
struct HotRing {
  volatile uint32_t head, tail, dropped;
  TraceRec *rec;
};
static HotRing hot[2];
static TraceRec *arch;
static uint32_t arch_n;
static volatile uint8_t pump_lock;
static const char *tr_names[64];
static char tr_kinds[64];

void __not_in_flash_func(halo_trace_put)(uint8_t ev, uint32_t t, uint16_t a, uint16_t b) {
  const uint32_t irq = save_and_disable_interrupts();
  const int c = get_core_num();
  HotRing &r = hot[c];
  const uint32_t h = r.head;
  if (r.rec && h - r.tail < HOT_N) {
    r.rec[h & (HOT_N - 1)] = {t, a, (uint16_t)((ev & 63) | (c << 6) | ((b & 511) << 7))};
    __atomic_store_n(&r.head, h + 1, __ATOMIC_RELEASE);
  } else {
    r.dropped = r.dropped + 1;
  }
  restore_interrupts(irq);
}
static bool pump_take() {
  return !__atomic_test_and_set(&pump_lock, __ATOMIC_ACQUIRE);
}
static void pump_give() {
  __atomic_clear(&pump_lock, __ATOMIC_RELEASE);
}
static void pump_locked() {
  for (auto &r : hot) {
    if (!r.rec) continue;
    const uint32_t h = __atomic_load_n(&r.head, __ATOMIC_ACQUIRE);
    for (uint32_t i = r.tail; i != h; i++) arch[arch_n++ & (ARCH_N - 1)] = r.rec[i & (HOT_N - 1)];
    __atomic_store_n(&r.tail, h, __ATOMIC_RELEASE);
  }
}
void halo_trace_pump() {
  if (!halo_trace_on || !arch || !pump_take()) return;
  pump_locked();
  pump_give();
}
void halo_trace_name(uint8_t ev, const char *name, char kind) {
  if (ev < 64) tr_names[ev] = name, tr_kinds[ev] = kind;
}

static void trace_enable(bool on) {
  if (on) {
    for (auto &r : hot)
      if (!r.rec) r.rec = (TraceRec *)malloc(HOT_N * sizeof(TraceRec));
    if (!arch) arch = (TraceRec *)malloc(ARCH_N * sizeof(TraceRec));
    if (!hot[0].rec || !hot[1].rec || !arch) return (void)LOG("trace: no memory\n");
    halo_trace_on = false;
    while (!pump_take()) delay(1);
    for (auto &r : hot) r.tail = r.head, r.dropped = 0;
    arch_n = 0;
    pump_give();
  }
  halo_trace_on = on;
}

static void trace_tick() {
  if (!halo_trace_on) return;
  halo_trace_pump();
  static uint32_t at;
  if (millis() - at < 100) return;
  at = millis();
  trace_count(TR_HEAP, heap_caps_get_free_size(MALLOC_CAP_DEFAULT) / 1024);
}

static void trace_dump() {
  if (!arch) return Serial.println("TRACE 0 0 0"), (void)Serial.println("TRACE END 0");
  const bool was_on = halo_trace_on;
  halo_trace_on = false;
  delay(2);
  while (!pump_take()) delay(1);
  pump_locked();
  const uint32_t n = min<uint32_t>(arch_n, ARCH_N), first = arch_n - n;
  uint32_t sum = 0;
  for (uint32_t i = 0; i < n; i++) {
    const TraceRec &r = arch[(first + i) & (ARCH_N - 1)];
    sum += r.t + (r.a | ((uint32_t)r.m << 16));
  }
  halo_serial_binary(true);
  Serial.printf("TRACE %lu %lu %lu\n", (unsigned long)n, (unsigned long)(hot[0].dropped + hot[1].dropped), (unsigned long)trace_now());
  Serial.print("NAMES");
  for (int i = 0; i < 64; i++)
    if (tr_names[i]) Serial.printf(" %d:%c:%s", i, tr_kinds[i], tr_names[i]);
  Serial.println();
  Serial.print("CMDS");
  for (int i = 0; i < command_count; i++) Serial.printf(" %s", commands[i].name);
  Serial.println();
  const uint32_t s0 = first & (ARCH_N - 1), n0 = min<uint32_t>(n, ARCH_N - s0);
  if (hc_serial_all((const uint8_t *)(arch + s0), n0 * sizeof(TraceRec)))
    hc_serial_all((const uint8_t *)arch, (n - n0) * sizeof(TraceRec));
  Serial.printf("\nTRACE END %lu\n", (unsigned long)sum);
  halo_serial_binary(false);
  pump_give();
  halo_trace_on = was_on;
}

// ---------- sys: the tasks, the memory, the load ----------
extern "C" char __flash_binary_end;

static void cmd_sys(const char *) {
  static struct {
    TaskHandle_t h;
    uint32_t run;
  } prev[24];
  static uint32_t prev_total;
  static int prev_n;
  TaskStatus_t st[24];
  configRUN_TIME_COUNTER_TYPE total;
  const int n = uxTaskGetSystemState(st, 24, &total);
  const uint32_t dt = (uint32_t)total - prev_total;
  halo_serial_binary(true);
  Serial.printf("sys: up %.1f s, cpu %lu MHz, panel bus %.1f MHz\n", millis() / 1000.0f, (unsigned long)getCpuFrequencyMhz(),
                hd_bus_hz() / 1e6f);
  const uint32_t c = MALLOC_CAP_INTERNAL;
  Serial.printf("memory: internal free %u KB of %u (largest %u KB, lowest ever %u KB), dma %u KB, psram free 0 KB of 0\n",
                heap_caps_get_free_size(c) / 1024, heap_caps_get_total_size(c) / 1024, heap_caps_get_largest_free_block(c) / 1024,
                heap_caps_get_minimum_free_size(c) / 1024, heap_caps_get_free_size(c) / 1024);
  Serial.printf("program: %lu of %lu bytes\n", (unsigned long)((uintptr_t)&__flash_binary_end - XIP_BASE), (unsigned long)HALO_RP_APP_MAX);
  float load[2] = {0, 0};
  Serial.println("tasks: name             core prio stack_free  cpu%");
  for (int i = 0; i < n; i++) {
    const uint32_t run = st[i].ulRunTimeCounter;
    uint32_t was = 0;
    for (int k = 0; k < prev_n; k++)
      if (prev[k].h == st[i].xHandle) was = prev[k].run;
    const float pct = dt ? 100.0f * (run - was) / dt : 0;
    const uint32_t on = st[i].uxCoreAffinityMask & 3;
    if (!strncmp(st[i].pcTaskName, "IDLE", 4) && (on == 1 || on == 2)) load[on - 1] = 100 - pct;
    Serial.printf("  %-18s %4s %4u %10lu %5.1f\n", st[i].pcTaskName, on == 1 ? "0" : on == 2 ? "1" : "any",
                  (unsigned)st[i].uxCurrentPriority, (unsigned long)st[i].usStackHighWaterMark * 4, pct);
  }
  for (int i = 0; i < n; i++) prev[i] = {st[i].xHandle, (uint32_t)st[i].ulRunTimeCounter};
  prev_n = n, prev_total = total;
  Serial.printf("load: core0 %.0f%%, core1 %.0f%%\n", load[0], load[1]);
  int fly, queued, free_bufs;
  hd_state(&fly, &queued, &free_bufs);
  Serial.printf("display: dma %s, queued %d, free buffers %d of %d\n", fly >= 0 ? "busy" : "idle", queued, free_bufs, hd_buffers());
  Serial.printf("temp %.1f C, vsync %lu us, trace %s\n", temperatureRead(), (unsigned long)hd_te_period(), halo_trace_on ? "on" : "off");
  halo_serial_binary(false);
}

static void trace_setup() {
  static const struct {
    uint8_t ev;
    const char *name;
    char kind;
  } N[] = {{TR_TE, "te", 'i'}, {TR_SCAN, "scan", 'i'}, {TR_DMA, "dma", 'X'}, {TR_BLIT_WAIT, "buffer wait", 'X'}, {TR_TOUCH, "touch irq", 'i'},
           {TR_TOUCH_READ, "touch", 'i'}, {TR_CMD, "command", 'X'}, {TR_HEAP, "internal free KB", 'C'}};
  for (auto &t : N) halo_trace_name(t.ev, t.name, t.kind);
  halo_command("trace", [](const char *a) {
    if (!strcmp(a, "on")) trace_enable(true), LOG("trace: on\n");
    else if (!strcmp(a, "off")) trace_enable(false), LOG("trace: off\n");
    else if (!strcmp(a, "dump")) trace_dump();
    else Serial.println("trace on | off | dump");
  });
  halo_command("sys", cmd_sys);
}

#endif  // HALO_BOARD_RP2350_AMOLED18
