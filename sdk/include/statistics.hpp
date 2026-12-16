// The SDK core's stand-in for the firmwares' statistics.hpp: the SDK's stats
#pragma once
#include <cstdint>
#include "emu/sdk.hpp"
inline void update_frame_time(uint64_t frame_time) { emu::sdk::stats::frame_time(frame_time); }
inline void reset_frame_time() { emu::sdk::stats::reset(); }
