// The SDK core's stand-in for ESP-IDF's esp_attr.h: what the firmware puts in
// IRAM / DRAM, the core puts in internal RAM as its fast code and data
// (emu-sdk's include/emu/fast.h; the loader places them)
#pragma once
#include <stdbool.h> // (ESP-IDF's esp_attr.h brings these, and the core relies on it)
#include <stdint.h>

#include "emu/fast.h"

#define IRAM_ATTR EMU_SDK_FAST_CODE
#define DRAM_ATTR EMU_SDK_FAST_DATA
#define EXT_RAM_BSS_ATTR
#define WORD_ALIGNED_ATTR __attribute__((aligned(4)))
#define NOINLINE_ATTR __attribute__((noinline))
