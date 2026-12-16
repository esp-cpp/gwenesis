// The SDK core's stand-in for the firmwares' box-emu.hpp: the part of BoxEmu
// the Genesis port uses (port/genesis.cpp), on the emulator SDK's services,
// so the port's sources serve both builds. Also the little of fmt it prints
// with ({} and {:.1f}).
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <type_traits>

#include "emu/sdk.hpp"
#include "esp_attr.h"  // (the firmware's BoxEmu brings these)
#include "esp_timer.h"

struct GamepadState {
  bool a, b, x, y, select, start, up, down, left, right, l, r;
  bool operator==(const GamepadState &) const = default;
};

class BoxEmu {
public:
  static BoxEmu &get() {
    static BoxEmu box;
    return box;
  }

  GamepadState gamepad_state() const {
    using emu::sdk::Button;
    const emu::sdk::Buttons b = emu::sdk::input::buttons();
    return {b[Button::A],    b[Button::B],    b[Button::X],     b[Button::Y],
            b[Button::Select], b[Button::Start], b[Button::Up], b[Button::Down],
            b[Button::Left], b[Button::Right], b[Button::L],    b[Button::R]};
  }
  bool is_muted() const { return emu::sdk::audio::muted(); }
  void audio_sample_rate(int hz) { emu::sdk::audio::sample_rate(static_cast<uint32_t>(hz)); }
  size_t play_audio(const uint8_t *data, size_t bytes) {
    constexpr size_t frame = 2 * sizeof(int16_t);
    return emu::sdk::audio::play(reinterpret_cast<const int16_t *>(data), static_cast<uint32_t>(bytes / frame)) * frame;
  }

  uint8_t *frame_buffer0() const { return emu::sdk::video::frame_buffer(0); }
  uint8_t *frame_buffer1() const { return emu::sdk::video::frame_buffer(1); }
  void native_size(size_t width, size_t height, int pitch = -1) {
    emu::sdk::video::native_size(static_cast<uint32_t>(width), static_cast<uint32_t>(height), pitch);
  }
  void palette(const uint16_t *rgb565, size_t count = 256) {
    emu::sdk::video::palette(rgb565, rgb565 ? static_cast<uint32_t>(count) : 0);
  }
  bool frame_slot_free() const { return emu::sdk::video::frame_slot_free(); }
  void push_frame(const void *frame) { emu::sdk::video::push_frame(frame); }

  // the firmware's display-path counters (the perf report's): not in the SDK
  uint32_t frames_dropped() const { return 0; }
  uint32_t frames_blitted() const { return 0; }
  uint32_t blit_cycles() const { return 0; }
};

namespace fmt {
namespace detail {
template <class T> void format_one(std::string &out, std::string_view spec, const T &v) {
  char buf[48];
  using U = std::decay_t<T>;
  if constexpr (std::is_same_v<U, bool>) {
    out += v ? "true" : "false";
    return;
  } else if constexpr (std::is_floating_point_v<U>) {
    snprintf(buf, sizeof buf, spec == ".1f" ? "%.1f" : spec == ".2f" ? "%.2f" : "%g", static_cast<double>(v));
  } else if constexpr (std::is_enum_v<U>) {
    snprintf(buf, sizeof buf, "%lld", static_cast<long long>(v));
  } else if constexpr (std::is_integral_v<U> && std::is_signed_v<U>) {
    snprintf(buf, sizeof buf, "%lld", static_cast<long long>(v));
  } else if constexpr (std::is_integral_v<U>) {
    snprintf(buf, sizeof buf, "%llu", static_cast<unsigned long long>(v));
  } else if constexpr (std::is_pointer_v<U> && !std::is_same_v<U, const char *> && !std::is_same_v<U, char *>) {
    snprintf(buf, sizeof buf, "%p", static_cast<const void *>(v));
  } else {
    out += std::string_view(v);
    return;
  }
  out += buf;
}
} // namespace detail

/// fmt::print for {} and {:<spec>} (floats: .1f / .2f), to stdout
template <class... Args> void print(std::string_view f, const Args &...args) {
  std::string out;
  size_t at = 0;
  const auto next = [&](const auto &v) {
    const size_t open = f.find('{', at), close = open == f.npos ? f.npos : f.find('}', open);
    if (close == f.npos) {
      return;
    }
    out.append(f.substr(at, open - at));
    std::string_view field = f.substr(open + 1, close - open - 1);
    detail::format_one(out, field.size() && field[0] == ':' ? field.substr(1) : std::string_view{}, v);
    at = close + 1;
  };
  (next(args), ...);
  out.append(f.substr(at));
  fputs(out.c_str(), stdout);
}
} // namespace fmt
