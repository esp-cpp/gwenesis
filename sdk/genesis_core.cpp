// The Genesis core as an emulator-SDK core (esp-cpp/emu-sdk): the port's own
// code (port/genesis.cpp, built with sdk/include's stand-ins for the
// firmware's headers) behind emu::sdk::Core.
#include <cstdio>

#include "emu/sdk.hpp"
#include "genesis.hpp"

namespace sdk = emu::sdk;

namespace {

constexpr uint16_t kWidth = 320, kHeight = 224;

// the settings (the firmware's pause menu): the 68000 clock, where the core
// is built with it (as the box's firmware builds it: sdk/CMakeLists.txt)
#ifdef M68K_OVERCLOCK_SHIFT
const char *const kClocks[] = {"Normal", "125%"};
const sdk::settings::Setting kSettings[] = {
    {.key = "cpu_clock",
     .label = "68000 clock",
     .kind = sdk::settings::Kind::Choice,
     .default_value = 0,
     .min = 0,
     .max = 0,
     .step = 0,
     .choices = kClocks,
     .choice_count = 2},
};
constexpr uint32_t kSettingCount = 1;
void apply_settings() { genesis_set_cpu_percent(sdk::settings::value(0) ? 125 : 100); }
#else
const sdk::settings::Setting *const kSettings = nullptr;
constexpr uint32_t kSettingCount = 0;
void apply_settings() {}
#endif

class GenesisCore final : public sdk::Core {
public:
  sdk::Status start(const sdk::LaunchInfo &game) noexcept override {
    if (!game.rom_data || !game.rom_size) {
      return sdk::Status::Unsupported; // (the port reads the ROM from memory)
    }
    apply_settings(); // (the clock: kept for init)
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

  void settings_changed() noexcept override { apply_settings(); }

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
    .settings = kSettings,
    .setting_count = kSettingCount,
};

} // namespace

EMU_SDK_CORE(s_info)
