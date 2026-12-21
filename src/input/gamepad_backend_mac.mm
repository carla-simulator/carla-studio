// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "input/gamepad_backend.h"

#import <Foundation/Foundation.h>
#import <GameController/GameController.h>

namespace carla_studio::input {

namespace {

bool pressed(GCControllerButtonInput *button) { return button != nil && button.isPressed; }

class MacGamepadBackend final : public GamepadBackend {
public:
  MacGamepadBackend() {
    if (@available(macOS 11.3, *)) {
      GCController.shouldMonitorBackgroundEvents = YES;
    }
  }

  QString name() const override { return QStringLiteral("GameController.framework"); }

  std::vector<GamepadSample> poll() override {
    std::vector<GamepadSample> out;
    @autoreleasepool {
      for (GCController *controller in GCController.controllers) {
        GCExtendedGamepad *pad = controller.extendedGamepad;
        if (pad == nil) continue;

        GamepadSample sample;
        NSString *label = controller.vendorName;
        if (label == nil) {
          label = controller.productCategory;
        }
        sample.info.name = label != nil ? QString::fromNSString(label) : QStringLiteral("Game Controller");
        sample.info.id = QString::number(reinterpret_cast<quintptr>((__bridge void *)controller), 16);

        GamepadState &s = sample.state;
        // GameController reports stick Y positive-up; the neutral state is positive-down.
        s.lx = static_cast<double>(pad.leftThumbstick.xAxis.value);
        s.ly = -static_cast<double>(pad.leftThumbstick.yAxis.value);
        s.rx = static_cast<double>(pad.rightThumbstick.xAxis.value);
        s.ry = -static_cast<double>(pad.rightThumbstick.yAxis.value);
        s.lt = static_cast<double>(pad.leftTrigger.value);
        s.rt = static_cast<double>(pad.rightTrigger.value);
        s.a = pressed(pad.buttonA);
        s.b = pressed(pad.buttonB);
        s.x = pressed(pad.buttonX);
        s.y = pressed(pad.buttonY);
        s.l1 = pressed(pad.leftShoulder);
        s.r1 = pressed(pad.rightShoulder);
        s.start = pressed(pad.buttonMenu);
        if (@available(macOS 10.14.1, *)) {
          s.l3 = pressed(pad.leftThumbstickButton);
          s.r3 = pressed(pad.rightThumbstickButton);
        }
        if (@available(macOS 10.15, *)) {
          s.back = pressed(pad.buttonOptions);
        }
        if (@available(macOS 11.0, *)) {
          s.guide = pressed(pad.buttonHome);
        }
        s.dpadUp = pad.dpad.up.isPressed;
        s.dpadDown = pad.dpad.down.isPressed;
        s.dpadLeft = pad.dpad.left.isPressed;
        s.dpadRight = pad.dpad.right.isPressed;
        out.push_back(std::move(sample));
      }
    }
    return out;
  }
};

}  // namespace

std::unique_ptr<GamepadBackend> createPlatformGamepadBackend() {
  return std::make_unique<MacGamepadBackend>();
}

}  // namespace carla_studio::input
