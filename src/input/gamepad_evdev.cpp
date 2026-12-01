// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "input/gamepad_evdev.h"

#include <cstring>

namespace carla_studio::input {

std::size_t parseInputEvents(const unsigned char *data, std::size_t length, std::size_t eventSize,
                             std::vector<RawEvdevEvent> &out) {
  if (!data || eventSize < 8) return 0;
  std::size_t count = 0;
  for (std::size_t off = 0; off + eventSize <= length; off += eventSize) {
    RawEvdevEvent ev;
    std::uint16_t type = 0, code = 0;
    std::int32_t value = 0;
    std::memcpy(&type, data + off + eventSize - 8, sizeof(type));
    std::memcpy(&code, data + off + eventSize - 6, sizeof(code));
    std::memcpy(&value, data + off + eventSize - 4, sizeof(value));
    ev.type = type;
    ev.code = code;
    ev.value = value;
    out.push_back(ev);
    ++count;
  }
  return count;
}

EvdevDecoder::EvdevDecoder(const GamepadProfile &profile,
                           const std::array<AxisRange, evdev::AbsBits> &ranges)
    : profile_(profile), ranges_(ranges) {
  for (std::size_t i = 0; i < raw_.size(); ++i) {
    raw_[i] = ranges_[i].min;
  }
  // Sticks rest at the middle of their range, triggers at the minimum.
  for (int code : {profile_.axisLX, profile_.axisLY, profile_.axisRX, profile_.axisRY,
                   profile_.hatX, profile_.hatY}) {
    if (code >= 0 && code < evdev::AbsBits) {
      const AxisRange r = ranges_[static_cast<std::size_t>(code)];
      raw_[static_cast<std::size_t>(code)] = r.min + (r.max - r.min) / 2;
    }
  }
}

void EvdevDecoder::setAxisValue(int code, int value) {
  if (code < 0 || code >= evdev::AbsBits) return;
  raw_[static_cast<std::size_t>(code)] = value;
  dirty_ = true;
}

void EvdevDecoder::setKeyState(int code, bool down) {
  if (code < 0 || code >= evdev::KeyBits) return;
  keys_.set(static_cast<std::size_t>(code), down);
  dirty_ = true;
}

bool EvdevDecoder::feed(const RawEvdevEvent &event) {
  if (event.type == evdev::EvSyn) {
    if (event.code == evdev::SynDropped) {
      resync_ = true;
      discarding_ = true;
      dirty_ = false;
      return false;
    }
    if (event.code == evdev::SynReport) {
      if (discarding_) {
        discarding_ = false;
        return false;
      }
      return commit();
    }
    return false;
  }
  if (discarding_) return false;
  if (event.type == evdev::EvAbs) {
    setAxisValue(event.code, event.value);
  } else if (event.type == evdev::EvKey) {
    // value 2 is auto-repeat; it never changes the pressed state.
    if (event.value == 0 || event.value == 1) setKeyState(event.code, event.value == 1);
  }
  return false;
}

bool EvdevDecoder::commit() {
  if (!dirty_) return false;
  dirty_ = false;
  const GamepadState before = state_;
  recompute();
  return !(before == state_);
}

void EvdevDecoder::recompute() {
  auto rangeOf = [&](int code) { return ranges_[static_cast<std::size_t>(code)]; };
  auto stick = [&](int code, bool invert) {
    if (code < 0) return 0.0;
    const AxisRange r = rangeOf(code);
    const double v = normalizeStick(raw_[static_cast<std::size_t>(code)], r.min, r.max);
    return invert ? -v : v;
  };
  auto trigger = [&](int axis, int button) {
    double v = 0.0;
    if (axis >= 0) {
      const AxisRange r = rangeOf(axis);
      v = normalizeTrigger(raw_[static_cast<std::size_t>(axis)], r.min, r.max);
    }
    if (axis < 0 && button >= 0 && button < evdev::KeyBits && keys_.test(static_cast<std::size_t>(button))) v = 1.0;
    return v;
  };
  auto key = [&](int code) {
    return code >= 0 && code < evdev::KeyBits && keys_.test(static_cast<std::size_t>(code));
  };
  auto hat = [&](int code) {
    if (code < 0) return 0;
    const AxisRange r = rangeOf(code);
    const int mid = r.min + (r.max - r.min) / 2;
    const int v = raw_[static_cast<std::size_t>(code)];
    return v < mid ? -1 : (v > mid ? 1 : 0);
  };

  GamepadState s;
  s.lx = stick(profile_.axisLX, profile_.invertLX);
  s.ly = stick(profile_.axisLY, profile_.invertLY);
  s.rx = stick(profile_.axisRX, profile_.invertRX);
  s.ry = stick(profile_.axisRY, profile_.invertRY);
  s.lt = trigger(profile_.axisLT, profile_.btnLT);
  s.rt = trigger(profile_.axisRT, profile_.btnRT);
  s.a = key(profile_.btnA);
  s.b = key(profile_.btnB);
  s.x = key(profile_.btnX);
  s.y = key(profile_.btnY);
  s.l1 = key(profile_.btnL1);
  s.r1 = key(profile_.btnR1);
  s.l3 = key(profile_.btnL3);
  s.r3 = key(profile_.btnR3);
  s.start = key(profile_.btnStart);
  s.back = key(profile_.btnBack);
  s.guide = key(profile_.btnGuide);
  const int hx = hat(profile_.hatX);
  const int hy = hat(profile_.hatY);
  s.dpadLeft = hx < 0 || key(profile_.btnDpadLeft);
  s.dpadRight = hx > 0 || key(profile_.btnDpadRight);
  s.dpadUp = hy < 0 || key(profile_.btnDpadUp);
  s.dpadDown = hy > 0 || key(profile_.btnDpadDown);
  state_ = s;
}

}  // namespace carla_studio::input
