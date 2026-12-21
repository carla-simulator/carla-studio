// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "input/gamepad_mapping.h"

#include <array>
#include <bitset>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace carla_studio::input {

struct RawEvdevEvent {
  std::uint16_t type = 0;
  std::uint16_t code = 0;
  std::int32_t value = 0;
};

// Splits a buffer read from /dev/input/event* into events. eventSize is
// sizeof(struct input_event) on the running system (the timestamp comes
// first and its width varies; type/code/value are always the last 8 bytes).
// A trailing partial record is ignored. Returns the number of events parsed.
std::size_t parseInputEvents(const unsigned char *data, std::size_t length, std::size_t eventSize,
                             std::vector<RawEvdevEvent> &out);

// Accumulates evdev events into a GamepadState, committing on SYN_REPORT.
class EvdevDecoder {
public:
  EvdevDecoder() = default;
  EvdevDecoder(const GamepadProfile &profile, const std::array<AxisRange, evdev::AbsBits> &ranges);

  void setAxisValue(int code, int value);
  void setKeyState(int code, bool down);

  // Recomputes the state if inputs changed; true when the state differs.
  bool commit();

  // Returns true when a SYN_REPORT committed a changed state.
  bool feed(const RawEvdevEvent &event);

  // Set after SYN_DROPPED; the caller re-reads the device state, then calls
  // clearResync().
  bool needsResync() const { return resync_; }
  void clearResync() { resync_ = false; }

  const GamepadState &state() const { return state_; }
  const GamepadProfile &profile() const { return profile_; }

private:
  void recompute();

  GamepadProfile profile_;
  std::array<AxisRange, evdev::AbsBits> ranges_{};
  std::array<int, evdev::AbsBits> raw_{};
  std::bitset<evdev::KeyBits> keys_;
  GamepadState state_;
  bool dirty_ = false;
  bool resync_ = false;
  bool discarding_ = false;
};

}  // namespace carla_studio::input
