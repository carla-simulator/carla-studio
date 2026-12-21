// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "input/gamepad_mapping.h"

#include <QDir>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>

#include <algorithm>
#include <cmath>
#include <vector>

namespace carla_studio::input {

namespace {

constexpr KnownPad kKnownPads[] = {
  {0x054c, 0x0ce6, "Sony DualSense", PadLayout::PlayStation},
  {0x054c, 0x0df2, "Sony DualSense Edge", PadLayout::PlayStation},
  {0x054c, 0x05c4, "Sony DualShock 4", PadLayout::PlayStation},
  {0x054c, 0x09cc, "Sony DualShock 4 (v2)", PadLayout::PlayStation},
  {0x054c, 0x0268, "Sony DualShock 3", PadLayout::PlayStation},
  {0x045e, 0x028e, "Microsoft Xbox 360 Controller", PadLayout::Standard},
  {0x045e, 0x028f, "Microsoft Xbox 360 Wireless Controller", PadLayout::Standard},
  {0x045e, 0x02a1, "Microsoft Xbox 360 Wireless Receiver", PadLayout::Standard},
  {0x045e, 0x02d1, "Microsoft Xbox One Controller", PadLayout::Standard},
  {0x045e, 0x02dd, "Microsoft Xbox One Controller (2015)", PadLayout::Standard},
  {0x045e, 0x02e0, "Microsoft Xbox One S Controller (Bluetooth)", PadLayout::Standard},
  {0x045e, 0x02ea, "Microsoft Xbox One S Controller", PadLayout::Standard},
  {0x045e, 0x02fd, "Microsoft Xbox One S Controller (Bluetooth)", PadLayout::Standard},
  {0x045e, 0x0b00, "Microsoft Xbox Elite Series 2", PadLayout::Standard},
  {0x045e, 0x0b05, "Microsoft Xbox Elite Series 2 (Bluetooth)", PadLayout::Standard},
  {0x045e, 0x0b12, "Microsoft Xbox Series X|S Controller", PadLayout::Standard},
  {0x045e, 0x0b13, "Microsoft Xbox Series X|S Controller (Bluetooth)", PadLayout::Standard},
  {0x046d, 0xc21d, "Logitech Gamepad F310", PadLayout::Standard},
  {0x046d, 0xc21e, "Logitech Gamepad F510", PadLayout::Standard},
  {0x046d, 0xc21f, "Logitech Gamepad F710", PadLayout::Standard},
  {0x046d, 0xc216, "Logitech Dual Action / F310 (DirectInput)", PadLayout::LogitechDirectInput},
  {0x046d, 0xc218, "Logitech Rumblepad 2", PadLayout::LogitechDirectInput},
  {0x046d, 0xc219, "Logitech Cordless Rumblepad 2 / F710 (DirectInput)", PadLayout::LogitechDirectInput},
  {0x057e, 0x2009, "Nintendo Switch Pro Controller", PadLayout::Nintendo},
  {0x2dc8, 0x6001, "8BitDo SN30 Pro", PadLayout::Standard},
  {0x2dc8, 0x6100, "8BitDo SN30 Pro+", PadLayout::Standard},
  {0x2dc8, 0x6003, "8BitDo Pro 2", PadLayout::Standard},
  {0x2dc8, 0x3106, "8BitDo Pro 2 (Bluetooth)", PadLayout::Standard},
  {0x18d1, 0x9400, "Google Stadia Controller", PadLayout::Standard},
};

struct AxisField {
  const char *key;
  int GamepadProfile::*member;
};
struct ButtonField {
  const char *key;
  int GamepadProfile::*member;
};

constexpr AxisField kAxisFields[] = {
  {"lx", &GamepadProfile::axisLX}, {"ly", &GamepadProfile::axisLY},
  {"rx", &GamepadProfile::axisRX}, {"ry", &GamepadProfile::axisRY},
  {"lt", &GamepadProfile::axisLT}, {"rt", &GamepadProfile::axisRT},
  {"hat_x", &GamepadProfile::hatX}, {"hat_y", &GamepadProfile::hatY},
};

constexpr ButtonField kButtonFields[] = {
  {"a", &GamepadProfile::btnA}, {"b", &GamepadProfile::btnB},
  {"x", &GamepadProfile::btnX}, {"y", &GamepadProfile::btnY},
  {"l1", &GamepadProfile::btnL1}, {"r1", &GamepadProfile::btnR1},
  {"l3", &GamepadProfile::btnL3}, {"r3", &GamepadProfile::btnR3},
  {"start", &GamepadProfile::btnStart}, {"back", &GamepadProfile::btnBack},
  {"guide", &GamepadProfile::btnGuide},
  {"lt", &GamepadProfile::btnLT}, {"rt", &GamepadProfile::btnRT},
  {"dpad_up", &GamepadProfile::btnDpadUp}, {"dpad_down", &GamepadProfile::btnDpadDown},
  {"dpad_left", &GamepadProfile::btnDpadLeft}, {"dpad_right", &GamepadProfile::btnDpadRight},
};

bool hasAbs(const EvdevCaps &caps, int code) {
  return code >= 0 && code < evdev::AbsBits && caps.abs.test(static_cast<std::size_t>(code));
}

bool hasKey(const EvdevCaps &caps, int code) {
  return code >= 0 && code < evdev::KeyBits && caps.keys.test(static_cast<std::size_t>(code));
}

double clampUnit(double v, double lo, double hi) { return std::min(hi, std::max(lo, v)); }

void pruneAxes(GamepadProfile &p, const EvdevCaps &caps) {
  for (int GamepadProfile::*m : {&GamepadProfile::axisLX, &GamepadProfile::axisLY,
                                 &GamepadProfile::axisRX, &GamepadProfile::axisRY,
                                 &GamepadProfile::axisLT, &GamepadProfile::axisRT,
                                 &GamepadProfile::hatX, &GamepadProfile::hatY}) {
    if (!hasAbs(caps, p.*m)) {
      p.*m = -1;
    }
  }
}

// Joydev numbering: codes from BTN_JOYSTICK upwards first, then the lower ones.
std::vector<int> jsButtonOrder(const EvdevCaps &caps) {
  std::vector<int> order;
  for (int code = evdev::BtnTrigger; code < evdev::KeyBits; ++code) {
    if (hasKey(caps, code)) order.push_back(code);
  }
  for (int code = 0x100; code < evdev::BtnTrigger; ++code) {
    if (hasKey(caps, code)) order.push_back(code);
  }
  return order;
}

bool parseCode(const QJsonValue &v, int *out) {
  if (v.isDouble()) {
    *out = v.toInt(-1);
    return true;
  }
  if (v.isString()) {
    bool ok = false;
    const int n = v.toString().trimmed().toInt(&ok, 0);
    if (ok) *out = n;
    return ok;
  }
  return false;
}

bool parseHex16(const QJsonValue &v, std::uint16_t *out) {
  int n = 0;
  if (v.isString()) {
    bool ok = false;
    QString text = v.toString().trimmed();
    if (text.startsWith("0x", Qt::CaseInsensitive)) text = text.mid(2);
    n = text.toInt(&ok, 16);
    if (!ok) return false;
  } else if (!parseCode(v, &n)) {
    return false;
  }
  if (n < 0 || n > 0xffff) return false;
  *out = static_cast<std::uint16_t>(n);
  return true;
}

}  // namespace

const KnownPad *findKnownPad(std::uint16_t vid, std::uint16_t pid) {
  for (const KnownPad &pad : kKnownPads) {
    if (pad.vid == vid && pad.pid == pid) return &pad;
  }
  return nullptr;
}

QString knownPadName(std::uint16_t vid, std::uint16_t pid) {
  const KnownPad *pad = findKnownPad(vid, pid);
  return pad ? QString::fromLatin1(pad->name) : QString();
}

bool looksLikeGamepad(const EvdevCaps &caps) {
  if (!hasAbs(caps, evdev::AbsX) || !hasAbs(caps, evdev::AbsY)) return false;
  if (hasKey(caps, evdev::BtnSouth)) return true;
  // 0x14a is BTN_TOUCH: tablets and touchpads, not controllers.
  return hasKey(caps, evdev::BtnTrigger) && !hasKey(caps, 0x14a);
}

GamepadProfile buildProfile(PadLayout layout, const EvdevCaps &caps) {
  GamepadProfile p;
  if (layout == PadLayout::LogitechDirectInput) {
    p.axisRX = evdev::AbsZ;
    p.axisRY = evdev::AbsRz;
    p.axisLT = p.axisRT = -1;
    p.btnX = 0x120; p.btnA = 0x121; p.btnB = 0x122; p.btnY = 0x123;
    p.btnL1 = 0x124; p.btnR1 = 0x125;
    p.btnLT = 0x126; p.btnRT = 0x127;
    p.btnBack = 0x128; p.btnStart = 0x129;
    p.btnL3 = 0x12a; p.btnR3 = 0x12b;
    p.btnGuide = -1;
    p.btnDpadUp = p.btnDpadDown = p.btnDpadLeft = p.btnDpadRight = -1;
    pruneAxes(p, caps);
    return p;
  }

  if (layout == PadLayout::PlayStation || layout == PadLayout::Nintendo) {
    // Same physical positions as an Xbox pad: west is X, north is Y.
    p.btnX = evdev::BtnWest;
    p.btnY = evdev::BtnNorth;
  }

  if (!hasAbs(caps, evdev::AbsRx) || !hasAbs(caps, evdev::AbsRy)) {
    if (hasAbs(caps, evdev::AbsZ) && hasAbs(caps, evdev::AbsRz)) {
      p.axisRX = evdev::AbsZ;
      p.axisRY = evdev::AbsRz;
      p.axisLT = p.axisRT = -1;
    }
  }

  if (layout == PadLayout::LegacyIndexed) {
    const std::vector<int> order = jsButtonOrder(caps);
    auto at = [&](std::size_t i) { return i < order.size() ? order[i] : -1; };
    p.btnA = at(0); p.btnB = at(1); p.btnX = at(2); p.btnY = at(3);
    p.btnL1 = at(4); p.btnR1 = at(5);
    p.btnBack = at(6); p.btnStart = at(7); p.btnGuide = at(8);
    p.btnL3 = at(9); p.btnR3 = at(10);
    p.btnLT = p.btnRT = -1;
    p.btnDpadUp = p.btnDpadDown = p.btnDpadLeft = p.btnDpadRight = -1;
  }

  pruneAxes(p, caps);
  return p;
}

void applyOverride(GamepadProfile &profile, const ProfileOverride &ov) {
  for (const auto &entry : ov.codes) {
    const QString &key = entry.first;
    const int code = entry.second < 0 ? -1 : entry.second;
    if (key.startsWith("axes.")) {
      const QString name = key.mid(5);
      for (const AxisField &f : kAxisFields) {
        if (name == QLatin1String(f.key)) profile.*f.member = code;
      }
    } else if (key.startsWith("buttons.")) {
      const QString name = key.mid(8);
      for (const ButtonField &f : kButtonFields) {
        if (name == QLatin1String(f.key)) profile.*f.member = code;
      }
    }
  }
  for (const QString &name : ov.invert) {
    if (name == "lx") profile.invertLX = true;
    else if (name == "ly") profile.invertLY = true;
    else if (name == "rx") profile.invertRX = true;
    else if (name == "ry") profile.invertRY = true;
  }
}

GamepadProfile resolveProfile(std::uint16_t vid, std::uint16_t pid, const EvdevCaps &caps,
                              const QVector<ProfileOverride> &overrides) {
  const KnownPad *known = findKnownPad(vid, pid);
  PadLayout layout = PadLayout::Standard;
  if (known) {
    layout = known->layout;
  } else if (!hasKey(caps, evdev::BtnSouth)) {
    layout = PadLayout::LegacyIndexed;
  }
  GamepadProfile profile = buildProfile(layout, caps);
  if (known) profile.name = QString::fromLatin1(known->name);
  for (const ProfileOverride &ov : overrides) {
    if (ov.vid == vid && ov.pid == pid) applyOverride(profile, ov);
  }
  return profile;
}

bool parseMappingOverrides(const QByteArray &json, QVector<ProfileOverride> *out, QString *error) {
  auto fail = [&](const QString &msg) {
    if (error) *error = msg;
    return false;
  };
  QJsonParseError parseError;
  const QJsonDocument doc = QJsonDocument::fromJson(json, &parseError);
  if (doc.isNull() || !doc.isObject()) {
    return fail(parseError.error != QJsonParseError::NoError ? parseError.errorString()
                                                              : QStringLiteral("top level must be an object"));
  }
  const QJsonArray devices = doc.object().value("devices").toArray();
  QVector<ProfileOverride> result;
  for (const QJsonValue &devValue : devices) {
    const QJsonObject dev = devValue.toObject();
    ProfileOverride ov;
    if (!parseHex16(dev.value("vid"), &ov.vid) || !parseHex16(dev.value("pid"), &ov.pid)) {
      return fail(QStringLiteral("device entry needs valid \"vid\" and \"pid\""));
    }
    for (const char *group : {"axes", "buttons"}) {
      const QJsonObject codes = dev.value(QLatin1String(group)).toObject();
      for (auto it = codes.begin(); it != codes.end(); ++it) {
        bool known = false;
        if (QLatin1String(group) == QLatin1String("axes")) {
          for (const AxisField &f : kAxisFields) known = known || it.key() == QLatin1String(f.key);
        } else {
          for (const ButtonField &f : kButtonFields) known = known || it.key() == QLatin1String(f.key);
        }
        int code = -1;
        if (!known || !parseCode(it.value(), &code)) {
          return fail(QStringLiteral("bad entry %1.%2").arg(QLatin1String(group), it.key()));
        }
        ov.codes.append({QStringLiteral("%1.%2").arg(QLatin1String(group), it.key()), code});
      }
    }
    for (const QJsonValue &name : dev.value("invert").toArray()) {
      const QString n = name.toString();
      if (n != "lx" && n != "ly" && n != "rx" && n != "ry") {
        return fail(QStringLiteral("bad invert entry %1").arg(n));
      }
      ov.invert.append(n);
    }
    result.append(ov);
  }
  if (out) *out = result;
  return true;
}

QString defaultMappingFilePath() {
  const QByteArray env = qgetenv("CARLA_STUDIO_GAMEPAD_MAPPINGS");
  if (!env.isEmpty()) return QString::fromLocal8Bit(env);
  return QDir::homePath() + QStringLiteral("/.config/carla-studio/gamepad_mappings.json");
}

double normalizeStick(int value, int min, int max) {
  if (max <= min) return 0.0;
  const double center = (static_cast<double>(min) + static_cast<double>(max)) / 2.0;
  const double half = (static_cast<double>(max) - static_cast<double>(min)) / 2.0;
  return clampUnit((static_cast<double>(value) - center) / half, -1.0, 1.0);
}

double normalizeTrigger(int value, int min, int max) {
  if (max <= min) return 0.0;
  return clampUnit((static_cast<double>(value) - static_cast<double>(min)) /
                   (static_cast<double>(max) - static_cast<double>(min)), 0.0, 1.0);
}

void applyStickDeadZone(double &x, double &y, double deadZone) {
  const double dz = clampUnit(deadZone, 0.0, 0.95);
  const double mag = std::hypot(x, y);
  if (mag <= dz || mag <= 0.0) {
    x = y = 0.0;
    return;
  }
  const double scale = std::min(1.0, (mag - dz) / (1.0 - dz)) / mag;
  x = clampUnit(x * scale, -1.0, 1.0);
  y = clampUnit(y * scale, -1.0, 1.0);
}

double applyTriggerDeadZone(double value, double deadZone) {
  const double dz = clampUnit(deadZone, 0.0, 0.95);
  if (value <= dz) return 0.0;
  return clampUnit((value - dz) / (1.0 - dz), 0.0, 1.0);
}

GamepadState applyDeadZones(GamepadState s, const GamepadConfig &config) {
  applyStickDeadZone(s.lx, s.ly, config.stickDeadZone);
  applyStickDeadZone(s.rx, s.ry, config.stickDeadZone);
  s.lt = applyTriggerDeadZone(s.lt, config.triggerDeadZone);
  s.rt = applyTriggerDeadZone(s.rt, config.triggerDeadZone);
  return s;
}

bool applyJsEvent(GamepadState &s, int type, int number, int value) {
  type &= ~JsEventInit;
  if (type == JsEventAxis) {
    const double v = clampUnit(static_cast<double>(value) / 32767.0, -1.0, 1.0);
    switch (number) {
      case 0: s.lx = v; return true;
      case 1: s.ly = v; return true;
      case 2: s.lt = (v + 1.0) / 2.0; return true;
      case 3: s.rx = v; return true;
      case 4: s.ry = v; return true;
      case 5: s.rt = (v + 1.0) / 2.0; return true;
      case 6: s.dpadLeft = (v < -0.5); s.dpadRight = (v > 0.5); return true;
      case 7: s.dpadUp = (v < -0.5); s.dpadDown = (v > 0.5); return true;
      default: return false;
    }
  }
  if (type == JsEventButton) {
    const bool pressed = (value != 0);
    switch (number) {
      case 0: s.a = pressed; return true;
      case 1: s.b = pressed; return true;
      case 2: s.x = pressed; return true;
      case 3: s.y = pressed; return true;
      case 4: s.l1 = pressed; return true;
      case 5: s.r1 = pressed; return true;
      case 6: s.back = pressed; return true;
      case 7: s.start = pressed; return true;
      case 8: s.guide = pressed; return true;
      case 9: s.l3 = pressed; return true;
      case 10: s.r3 = pressed; return true;
      default: return false;
    }
  }
  return false;
}

}  // namespace carla_studio::input
