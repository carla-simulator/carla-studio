// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QString>

namespace carla_studio::input {

// Platform-neutral controller snapshot. Stick Y is positive when pushed
// down (evdev / legacy js convention); triggers are 0..1.
struct GamepadState {
  double lx = 0.0, ly = 0.0, rx = 0.0, ry = 0.0;
  double lt = 0.0, rt = 0.0;
  bool a = false, b = false, x = false, y = false;
  bool l1 = false, r1 = false, l3 = false, r3 = false;
  bool start = false, back = false, guide = false;
  bool dpadUp = false, dpadDown = false, dpadLeft = false, dpadRight = false;

  bool operator==(const GamepadState &) const = default;
};

enum class GamepadConnection { Unknown, Usb, Bluetooth };

struct GamepadConfig {
  double stickDeadZone = 0.08;
  double triggerDeadZone = 0.02;
};

struct GamepadDeviceInfo {
  QString id;
  QString name;
  GamepadConnection connection = GamepadConnection::Unknown;
};

}  // namespace carla_studio::input
