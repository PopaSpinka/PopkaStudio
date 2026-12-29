// esp_partition.h — this board's flash has no partition table: the one piece the firmware looks for is the Music
// player's tracks (firmware/music/music.bin), written by the studio at HALO_RP_MUSIC_AT (the passport's "music_at").
// The flash is in the address space, so to map it is to point at it.
#pragma once
#include <esp_err.h>
#include <hardware/regs/addressmap.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#define HALO_RP_MUSIC_AT 0xC00000
#define HALO_RP_MUSIC_SIZE 0x180000
typedef enum { ESP_PARTITION_TYPE_APP = 0, ESP_PARTITION_TYPE_DATA = 1 } esp_partition_type_t;
typedef enum { ESP_PARTITION_SUBTYPE_DATA_FAT = 0x81, ESP_PARTITION_SUBTYPE_DATA_SPIFFS = 0x82, ESP_PARTITION_SUBTYPE_ANY = 0xff } esp_partition_subtype_t;
typedef enum { ESP_PARTITION_MMAP_DATA = 0, ESP_PARTITION_MMAP_INST } esp_partition_mmap_memory_t;
typedef uint32_t esp_partition_mmap_handle_t;
typedef struct {
  uint32_t address, size;
  char label[17];
} esp_partition_t;
static inline const esp_partition_t *esp_partition_find_first(esp_partition_type_t, esp_partition_subtype_t, const char *label) {
  static const esp_partition_t music = {HALO_RP_MUSIC_AT, HALO_RP_MUSIC_SIZE, "ffat"};
  return label && !strcmp(label, music.label) ? &music : nullptr;
}
static inline bool esprp_part_in(const esp_partition_t *p, size_t at, size_t n) {
  return p && at <= p->size && n <= p->size - at;
}
static inline esp_err_t esp_partition_read(const esp_partition_t *p, size_t at, void *to, size_t n) {
  if (!esprp_part_in(p, at, n)) return ESP_FAIL;
  memcpy(to, (const void *)(XIP_BASE + p->address + at), n);
  return ESP_OK;
}
static inline esp_err_t esp_partition_mmap(const esp_partition_t *p, size_t at, size_t n, esp_partition_mmap_memory_t,
                                           const void **out, esp_partition_mmap_handle_t *h) {
  if (!esprp_part_in(p, at, n)) return ESP_FAIL;
  *out = (const void *)(XIP_BASE + p->address + at), *h = 1;
  return ESP_OK;
}
static inline void esp_partition_munmap(esp_partition_mmap_handle_t) {}
