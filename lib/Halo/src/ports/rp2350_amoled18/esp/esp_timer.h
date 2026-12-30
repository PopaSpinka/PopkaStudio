// esp_timer.h — and all else of ESP-IDF and the ESP32's Arduino that Halo and the firmware use, for an RP2350 (Halo.h
// includes it right after Arduino.h, in every file). The board's own code (ports/rp2350_amoled18) is written for the Pico
// SDK; this is only for what is shared with the ESP32 boards.
#pragma once

#include <Arduino.h>

#include <algorithm>
#include <cmath>
#include <initializer_list>

#include <FreeRTOS.h>
#include <semphr.h>
#include <task.h>
#include <hardware/clocks.h>
#include <hardware/sync.h>
#include <hardware/timer.h>
#include <pico/rand.h>

#include "esp_err.h"
#include "esp_heap_caps.h"

// ---------- Where code and data live ----------
#ifndef IRAM_ATTR
#define ESPRP_STR2(x) #x
#define ESPRP_STR(x) ESPRP_STR2(x)
#define IRAM_ATTR __attribute__((section(".time_critical.iram." ESPRP_STR(__COUNTER__))))
#endif
#ifndef DRAM_ATTR
#define DRAM_ATTR  // (initialised data is in RAM anyway)
#endif
#define EXT_RAM_BSS_ATTR
#ifndef RTC_NOINIT_ATTR
#define RTC_NOINIT_ATTR __attribute__((section(".uninitialized_data.halo")))
#endif

// ---------- Time ----------
static inline __attribute__((always_inline)) int64_t esp_timer_get_time() {
  return (int64_t)time_us_64();
}
static inline uint32_t esp_cpu_get_cycle_count() {  // (each core's own DWT counter: halo_rp_core.cpp starts them)
  return *(volatile uint32_t *)0xE0001004;
}
static inline uint32_t getCpuFrequencyMhz() {
  return clock_get_hz(clk_sys) / 1000000;
}
static inline float temperatureRead() {
  return analogReadTemp();
}
static inline uint32_t esp_random() {
  return get_rand_32();
}
void esp_restart();  // (halo_rp_core.cpp)
[[noreturn]] void esprp_no_memory(const char *what);  // the start ends: the port and the log stay (the same)

// ---------- FreeRTOS as ESP-IDF has it ----------
// A lock with the interrupts off, the same core may take it again. Not FreeRTOS's own critical section: that one is one
// lock for everything and is not for interrupts
struct portMUX_TYPE {
  volatile uint32_t owner;  // 0 — free, else the core + 1
  uint32_t depth, irq;
};
#define portMUX_INITIALIZER_UNLOCKED {0, 0, 0}
static inline __attribute__((always_inline)) void esprp_enter(portMUX_TYPE *m) {
  const uint32_t irq = save_and_disable_interrupts(), me = get_core_num() + 1;
  if (m->owner != me) {
    uint32_t want = 0;
    while (!__atomic_compare_exchange_n(&m->owner, &want, me, false, __ATOMIC_ACQUIRE, __ATOMIC_RELAXED)) want = 0;
    m->irq = irq, m->depth = 0;
  }
  m->depth++;
}
static inline __attribute__((always_inline)) void esprp_exit(portMUX_TYPE *m) {
  if (--m->depth) return;
  const uint32_t irq = m->irq;
  __atomic_store_n(&m->owner, 0u, __ATOMIC_RELEASE);
  restore_interrupts(irq);
}
#undef portENTER_CRITICAL
#undef portEXIT_CRITICAL
#undef portENTER_CRITICAL_ISR
#undef portEXIT_CRITICAL_ISR
#define portENTER_CRITICAL(m) esprp_enter(m)
#define portEXIT_CRITICAL(m) esprp_exit(m)
#define portENTER_CRITICAL_ISR(m) esprp_enter(m)
#define portEXIT_CRITICAL_ISR(m) esprp_exit(m)
#define taskENTER_CRITICAL_MUX(m) esprp_enter(m)

static inline BaseType_t xPortGetCoreID() {
  return get_core_num();
}
uint32_t ulTaskGetIdleRunTimeCounterForCore(BaseType_t core);  // µs that core has been idle (halo_rp_core.cpp)
// (a stack in bytes, as ESP-IDF counts it — FreeRTOS itself counts words)
static inline BaseType_t xTaskCreatePinnedToCore(TaskFunction_t fn, const char *name, uint32_t bytes, void *arg, UBaseType_t prio,
                                                 TaskHandle_t *h, BaseType_t core) {
  return xTaskCreateAffinitySet(fn, name, bytes / 4, arg, prio, core == 0 || core == 1 ? 1u << core : 3u, h);
}
#define xTaskCreatePinnedToCoreWithCaps(fn, name, bytes, arg, prio, h, core, caps) \
  xTaskCreatePinnedToCore(fn, name, bytes, arg, prio, h, core)

// ---------- The sketch's setup() and loop() ----------
// The core runs them in a task with 4 KB of stack and a priority over everything of ours. So the names mean the port's:
// it runs the sketch's in a task of its own, as an ESP32 does — 8 KB, the lowest priority, core 1 (halo_rp_core.cpp)
#ifndef HALO_RP_CORE
#define setup halo_sketch_setup
#define loop halo_sketch_loop
#endif
