// esp_heap_caps.h — one kind of memory on this board: everything asked for, "PSRAM" too, comes from the 520 KB
#pragma once
#include <malloc.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define MALLOC_CAP_32BIT (1 << 1)
#define MALLOC_CAP_8BIT (1 << 2)
#define MALLOC_CAP_DMA (1 << 3)
#define MALLOC_CAP_SPIRAM (1 << 10)
#define MALLOC_CAP_INTERNAL (1 << 11)
#define MALLOC_CAP_DEFAULT (1 << 12)
static inline void *heap_caps_malloc(size_t n, uint32_t) { return malloc(n); }
static inline void *heap_caps_calloc(size_t n, size_t size, uint32_t) { return calloc(n, size); }
static inline void *heap_caps_realloc(void *p, size_t n, uint32_t) { return realloc(p, n); }
static inline void heap_caps_free(void *p) { free(p); }
static inline void *heap_caps_aligned_alloc(size_t a, size_t n, uint32_t) { return memalign(a, n); }
static inline void *heap_caps_aligned_calloc(size_t a, size_t n, size_t size, uint32_t) {
  void *p = memalign(a, n * size);
  if (p) memset(p, 0, n * size);
  return p;
}
#define heap_caps_malloc_prefer(n, ...) malloc(n)
#define heap_caps_calloc_prefer(k, n, ...) calloc(k, n)
#define heap_caps_realloc_prefer(p, n, ...) realloc(p, n)
// (halo_rp_core.cpp) free, all and the least there ever was; PSRAM — 0
size_t heap_caps_get_free_size(uint32_t caps);
size_t heap_caps_get_total_size(uint32_t caps);
size_t heap_caps_get_minimum_free_size(uint32_t caps);
size_t heap_caps_get_largest_free_block(uint32_t caps);
