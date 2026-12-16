// The Genesis core as an emulator-SDK core (esp-cpp/emu-sdk): the port's own
// code (port/genesis.cpp, built with sdk/include's stand-ins for the
// firmware's headers) behind emu::sdk::Core.
#include <cstdio>

#include "emu/sdk.hpp"
#include "genesis.hpp"

namespace sdk = emu::sdk;

namespace {

constexpr uint16_t kWidth = 320, kHeight = 224;

class GenesisCore final : public sdk::Core {
public:
  sdk::Status start(const sdk::LaunchInfo &game) noexcept override {
    if (!game.rom_data || !game.rom_size) {
      return sdk::Status::Unsupported; // (the port reads the ROM from memory)
    }
    init_genesis(const_cast<uint8_t *>(game.rom_data), game.rom_size);
    // (a failed init has undone itself: deinit_genesis())
    return genesis_is_initialized() ? sdk::Status::Ok : sdk::Status::NoMemory;
  }

  void run() noexcept override { run_genesis_rom(); }

  void reset() noexcept override { reset_genesis(); }

  bool save_state(const char *path) noexcept override {
    if (!genesis_is_initialized() || !path || !*path) {
      return false;
    }
    save_genesis(path);
    return true;
  }

  bool load_state(const char *path) noexcept override {
    // (the port reads whatever the path opens: only an existing file)
    FILE *f = path && *path ? fopen(path, "rb") : nullptr;
    if (!f || !genesis_is_initialized()) {
      if (f) {
        fclose(f);
      }
      return false;
    }
    fclose(f);
    load_genesis(path);
    return true;
  }

  sdk::Frame frame() noexcept override {
    const auto buffer = get_genesis_video_buffer();
    if (buffer.empty()) {
      return {};
    }
    return {reinterpret_cast<const uint16_t *>(buffer.data()), kWidth, kHeight, kWidth};
  }

  void paused(bool) noexcept override {}

  void stop() noexcept override { deinit_genesis(); }
};

GenesisCore s_core;

const sdk::CoreInfo s_info = {
    .size = sizeof(sdk::CoreInfo),
    .sdk_version = sdk::kVersion,
    .name = "genesis",
    .version = GENESIS_CORE_VERSION,
    .save_extension = "_genesis.sav",
    .display_width = kWidth,
    .display_height = kHeight,
    .core = &s_core,
};

} // namespace

EMU_SDK_CORE(s_info)
