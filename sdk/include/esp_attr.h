// The SDK core's stand-in for ESP-IDF's esp_attr.h: a core's code and data
// are all in its own window (PSRAM); there is no IRAM / DRAM placement
#pragma once
#include <stdbool.h> // (ESP-IDF's esp_attr.h brings these, and the core relies on it)
#include <stdint.h>
#define IRAM_ATTR
#define DRAM_ATTR
#define EXT_RAM_BSS_ATTR
#define WORD_ALIGNED_ATTR __attribute__((aligned(4)))
#define NOINLINE_ATTR __attribute__((noinline))
