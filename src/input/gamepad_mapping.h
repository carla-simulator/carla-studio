// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include "input/gamepad_state.h"

#include <QByteArray>
#include <QString>
#include <QStringList>
#include <QVector>

#include <array>
#include <bitset>
#include <cstdint>
#include <utility>

// Platform-neutral mapping tables and normalisation. Nothing here touches
// the OS; evdev / js codes are mirrored as plain constants so the same code
// is unit-tested on every platform.
namespace carla_studio::input {

namespace evdev {
constexpr int EvSyn = 0x00, EvKey = 0x01, EvAbs = 0x03;
constexpr int SynReport = 0, SynDropped = 3;
constexpr int AbsX = 0x00, AbsY = 0x01, AbsZ = 0x02, AbsRx = 0x03, AbsRy = 0x04, AbsRz = 0x05;
constexpr int AbsHat0X = 0x10, AbsHat0Y = 0x11;
constexpr int BtnTrigger = 0x120, BtnSouth = 0x130, BtnEast = 0x131;
constexpr int BtnNorth = 0x133, BtnWest = 0x134;  // BTN_X / BTN_Y on xpad
constexpr int BtnTl = 0x136, BtnTr = 0x137, BtnTl2 = 0x138, BtnTr2 = 0x139;
constexpr int BtnSelect = 0x13a, BtnStart = 0x13b, BtnMode = 0x13c;
constexpr int BtnThumbL = 0x13d, BtnThumbR = 0x13e;
constexpr int BtnDpadUp = 0x220, BtnDpadDown = 0x221, BtnDpadLeft = 0x222, BtnDpadRight = 0x223;
constexpr int KeyBits = 0x300, AbsBits = 0x40;
}  // namespace evdev

struct AxisRange {
  int min = 0;
  int max = 0;
};

// Which evdev codes feed which logical control. -1 means "not present".
struct GamepadProfile {
  QString name;
  int axisLX = evdev::AbsX, axisLY = evdev::AbsY;
  int axisRX = evdev::AbsRx, axisRY = evdev::AbsRy;
  int axisLT = evdev::AbsZ, axisRT = evdev::AbsRz;
  int hatX = evdev::AbsHat0X, hatY = evdev::AbsHat0Y;
  int btnA = evdev::BtnSouth, btnB = evdev::BtnEast;
  int btnX = evdev::BtnNorth, btnY = evdev::BtnWest;
  int btnL1 = evdev::BtnTl, btnR1 = evdev::BtnTr;
  int btnL3 = evdev::BtnThumbL, btnR3 = evdev::BtnThumbR;
  int btnStart = evdev::BtnStart, btnBack = evdev::BtnSelect, btnGuide = evdev::BtnMode;
  int btnLT = evdev::BtnTl2, btnRT = evdev::BtnTr2;  // digital triggers
  int btnDpadUp = evdev::BtnDpadUp, btnDpadDown = evdev::BtnDpadDown;
  int btnDpadLeft = evdev::BtnDpadLeft, btnDpadRight = evdev::BtnDpadRight;
  bool invertLX = false, invertLY = false, invertRX = false, invertRY = false;
};

enum class PadLayout { Standard, PlayStation, Nintendo, LogitechDirectInput, LegacyIndexed };

struct KnownPad {
  std::uint16_t vid;
  std::uint16_t pid;
  const char *name;
  PadLayout layout;
};

struct EvdevCaps {
  std::bitset<evdev::KeyBits> keys;
  std::bitset<evdev::AbsBits> abs;
  std::array<AxisRange, evdev::AbsBits> range{};
};

// A user override for one VID:PID. Keys are "axes.<name>" / "buttons.<name>";
// a code < 0 disables the control.
struct ProfileOverride {
  std::uint16_t vid = 0;
  std::uint16_t pid = 0;
  QVector<std::pair<QString, int>> codes;
  QStringList invert;
};

const KnownPad *findKnownPad(std::uint16_t vid, std::uint16_t pid);
QString knownPadName(std::uint16_t vid, std::uint16_t pid);

// True when the capability set looks like a game controller (face buttons +
// two analogue axes); filters out mice, keyboards, touchpads and IMU nodes.
bool looksLikeGamepad(const EvdevCaps &caps);

GamepadProfile buildProfile(PadLayout layout, const EvdevCaps &caps);
GamepadProfile resolveProfile(std::uint16_t vid, std::uint16_t pid, const EvdevCaps &caps,
                              const QVector<ProfileOverride> &overrides = {});

bool parseMappingOverrides(const QByteArray &json, QVector<ProfileOverride> *out, QString *error);
void applyOverride(GamepadProfile &profile, const ProfileOverride &ov);
QString defaultMappingFilePath();

double normalizeStick(int value, int min, int max);
double normalizeTrigger(int value, int min, int max);
void applyStickDeadZone(double &x, double &y, double deadZone);
double applyTriggerDeadZone(double value, double deadZone);
GamepadState applyDeadZones(GamepadState state, const GamepadConfig &config);

// Legacy /dev/input/js* event mapping (button / axis index based).
constexpr int JsEventButton = 0x01, JsEventAxis = 0x02, JsEventInit = 0x80;
bool applyJsEvent(GamepadState &state, int type, int number, int value);

}  // namespace carla_studio::input
