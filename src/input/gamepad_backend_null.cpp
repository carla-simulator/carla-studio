// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "input/gamepad_backend.h"

namespace carla_studio::input {

namespace {

class NullGamepadBackend final : public GamepadBackend {
public:
  QString name() const override { return QStringLiteral("unsupported"); }
  std::vector<GamepadSample> poll() override { return {}; }
};

}  // namespace

std::unique_ptr<GamepadBackend> createPlatformGamepadBackend() {
  return std::make_unique<NullGamepadBackend>();
}

}  // namespace carla_studio::input
