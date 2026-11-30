// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "input/gamepad_mapping.h"
#include "input/gamepad_state.h"

#include <QString>
#include <QVector>

#include <memory>
#include <vector>

namespace carla_studio::input {

struct GamepadSample {
  GamepadDeviceInfo info;
  GamepadState state;  // normalised, dead zone not yet applied
};

// One implementation per platform; see gamepad_backend_*.{cpp,mm}.
class GamepadBackend {
public:
  virtual ~GamepadBackend() = default;
  virtual QString name() const = 0;
  virtual void setMappingOverrides(const QVector<ProfileOverride> &) {}
  // Detects hotplug and returns the current snapshot of every controller.
  virtual std::vector<GamepadSample> poll() = 0;
};

std::unique_ptr<GamepadBackend> createPlatformGamepadBackend();

}  // namespace carla_studio::input
