// updmode.h — Update mode for a watch without Wi-Fi (FN_UPDATER: a PopkaWatch project on a board whose passport says
// "updater" — the 2.06; docs/updater.md). The firmware over the air comes not to this one but to the updater, a small
// program of its own in the flash's other app slot (firmware/Updater, put there by the studio's USB Load). This file
// only goes there and keeps a way there whatever happens:
//   - the way in: um_go — the panel's Studio button (shade_watch.h), the command update, BOOT held UM_BOOT_MS;
//   - a firmware loaded by the updater boots "pending" (verifyRollbackLater): it is kept (marked valid) only once it
//     has run UM_PROVE_MS and been touched — the touch proves the way to the panel's button. A crash or a power cut
//     before that and the bootloader goes back to the other slot: the updater;
//   - UM_LOOP_N starts in a row that didn't reach UM_PROVE_MS (a crash, a watchdog, the PWR button held to cut the
//     power of a hung watch) — into the updater by itself (NVS "updmode": the count, one write a start).
// It costs: no wake-ups, no timers, no radio (docs/popkawatch-core.md) — a look at BOOT and the counter in loop(), one
// flash write a start and one a minute later. The updater is recognised by its mark at byte 0x120 of its image (the
// linker's .rodata_custom_desc: firmware/Updater/Updater.ino, UpdMark). The command upd — what is there; upd crash — a
// crash on purpose (the tests).
#pragma once
#if defined(FN_UPDATER) && FN_UPDATER && !defined(__EMSCRIPTEN__)
#include <Preferences.h>
#include <esp_ota_ops.h>
#include <driver/gpio.h>

#define UM_PROVE_MS 60000  // up this long (and touched): the firmware is good — kept; the start counter back to 0
#define UM_LOOP_N 3        // starts in a row that didn't last UM_PROVE_MS: into the updater
#define UM_BOOT_MS 8000    // BOOT held this long: into the updater

struct UmMark {  // (as firmware/Updater's UpdMark)
  char tag[16];
  uint32_t version;
  char board[16];
  char way[16];  // (the way up it was built for)
};

static bool um_proved, um_counted, um_touched;
static uint8_t um_starts;  // (this start's count, read at um_begin)

// The program in the other slot is the updater: its version (0 — not there: an old firmware, nothing, a broken image)
static uint32_t um_mark(const esp_partition_t **slot = nullptr, char *way = nullptr) {
  const esp_partition_t *p = esp_partition_find_first(ESP_PARTITION_TYPE_APP, ESP_PARTITION_SUBTYPE_APP_OTA_1, nullptr);
  if (slot) *slot = p;
  UmMark m;
  uint8_t magic = 0;
  if (!p || esp_partition_read(p, 0, &magic, 1) != ESP_OK || magic != 0xE9) return 0;
  if (esp_partition_read(p, 0x120, &m, sizeof m) != ESP_OK || strncmp(m.tag, "POPKA-UPDATER", sizeof m.tag)) return 0;
  if (way) snprintf(way, 16, "%.15s", m.way[0] ? m.way : "-");
  return m.version;
}

static uint32_t um_version() { return um_mark(); }  // (updset.h: Settings › Update — is there an updater)

// The core's question at the start (Arduino's initArduino): false — it marks this firmware good at once; true — it
// boots on "pending" and um_tick decides
#if !(defined(FN_OTA) && FN_OTA && FN_WIFI)  // (ota.h has its own)
extern "C" bool verifyRollbackLater() {
  return true;
}
#endif

static void um_count_write(uint8_t n) {
  Preferences p;
  if (p.begin("updmode", false)) p.putUChar("n", n), p.end();
}

// A firmware on trial kept now (why — for the log): the Power menu's Restart (device.h) — the user got to a menu and held
// a button there, the firmware works; without this the restart in its first minute rolled it back (12 Dec 2026)
static void um_keep(const char *why) {
  esp_ota_img_states_t st;
  const esp_partition_t *run = esp_ota_get_running_partition();
  if (run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
    esp_ota_mark_app_valid_cancel_rollback(), um_proved = true, LOG("update: the new firmware is kept (%s)\n", why);
  um_count_write(0);  // (a restart asked for is not a failure)
}

// Into the updater: its slot boots next (esp_ota_set_boot_partition checks the whole image first), then a restart
static void um_go(const char *why) {
  const esp_partition_t *p;
  if (!um_mark(&p)) return (void)LOG("update: no updater on the watch — Load once by USB\n");
  const esp_err_t e = esp_ota_set_boot_partition(p);
  if (e != ESP_OK) return (void)LOG("update: the updater can't be started (%s)\n", esp_err_to_name(e));
  LOG("update: into Update mode (%s)\n", why);
  Serial.flush();
  delay(150);
  esp_restart();
}

// setup(), first thing: this start counted — a software restart (ours, the updater's), a brownout, a deep sleep and
// the computer's reset over USB (a Load, the studio's tools) are not failures
static void um_begin() {
  const esp_reset_reason_t r = esp_reset_reason();
  Preferences p;
  uint8_t n = 0;
  if (p.begin("updmode", true)) n = p.getUChar("n", 0), p.end();
  if (r != ESP_RST_SW && r != ESP_RST_BROWNOUT && r != ESP_RST_DEEPSLEEP && r != ESP_RST_USB) {  // (USB: the computer's reset)
    um_starts = n < 250 ? n + 1 : n;
    um_count_write(um_starts);
  } else {
    um_starts = n;
  }
  bool back = false;  // (the updater's Back to watch: this same firmware again — kept at once, no trial)
  if (p.begin("updmode", false)) back = p.getBool("back", false), back && p.remove("back"), p.end();
  if (back) {
    esp_ota_img_states_t st;
    const esp_partition_t *run = esp_ota_get_running_partition();
    if (run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
      esp_ota_mark_app_valid_cancel_rollback(), um_proved = true;
  }
  if (um_starts >= UM_LOOP_N && um_mark()) {
    um_count_write(0);  // (back from the updater with the same firmware: three more chances)
    um_go("it didn't last a minute, again and again");
  }
  halo_command("update", [](const char *) { um_go("the command"); });
  halo_command("upd", [](const char *a) {
    if (!strcmp(a, "crash")) abort();  // (a test: a crash as a broken firmware's — docs/updater.md, "Как проверить")
    const esp_partition_t *run = esp_ota_get_running_partition();
    esp_ota_img_states_t st = ESP_OTA_IMG_UNDEFINED;
    if (run) esp_ota_get_state_partition(run, &st);
    char way[16] = "-";
    const uint32_t v = um_mark(nullptr, way);
    LOG("upd: updater v=%u way=%s; this firmware on %s, %s; starts not lasting a minute: %u\n", (unsigned)v, way, run ? run->label : "?",
        st == ESP_OTA_IMG_PENDING_VERIFY ? "on trial" : st == ESP_OTA_IMG_VALID ? "kept" : "loaded by USB", um_starts);
  });
}

// loop(): the trial's end, the counter's reset, BOOT held
static void um_tick() {
  const uint32_t ms = millis();
  if (halo_finger.down) um_touched = true;
  if (!um_counted && ms > UM_PROVE_MS) {
    um_counted = true;
    if (um_starts) um_count_write(0), um_starts = 0;
  }
  if (!um_proved && um_touched && ms > UM_PROVE_MS) {
    um_proved = true;
    esp_ota_img_states_t st;
    const esp_partition_t *run = esp_ota_get_running_partition();
    if (run && esp_ota_get_state_partition(run, &st) == ESP_OK && st == ESP_OTA_IMG_PENDING_VERIFY)
      esp_ota_mark_app_valid_cancel_rollback(), LOG("update: the new firmware is good — kept\n");
  }
  static uint32_t held;
  if (!gpio_get_level(GPIO_NUM_0)) {
    if (!held) held = ms | 1;
    else if (ms - held > UM_BOOT_MS) held = 0, um_go("BOOT held");
  } else {
    held = 0;
  }
}
#else
static void um_begin() {}
static void um_tick() {}
#endif
