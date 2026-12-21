// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

// Windows backend: XInput (Xbox 360 / One / Series pads and every pad that runs in XInput mode, e.g.
// Logitech F310 / F710 with the X switch, 8BitDo in X mode). The DLL is loaded at run time, so there is
// no link dependency and Studio still starts on a Windows without it. DualSense / DualShock 4 are not
// XInput devices; they work through Steam Input or DS4Windows, which present them as XInput.

#include "input/gamepad_backend.h"

#ifdef _WIN32

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>

#include <algorithm>
#include <chrono>

namespace carla_studio::input {

namespace {

// The few XInput types needed, declared here so no Windows SDK XInput header is required.
struct XInputGamepad {
  WORD  wButtons;
  BYTE  bLeftTrigger;
  BYTE  bRightTrigger;
  SHORT sThumbLX;
  SHORT sThumbLY;
  SHORT sThumbRX;
  SHORT sThumbRY;
};
struct XInputState {
  DWORD        dwPacketNumber;
  XInputGamepad Gamepad;
};

constexpr WORD kDpadUp = 0x0001, kDpadDown = 0x0002, kDpadLeft = 0x0004, kDpadRight = 0x0008;
constexpr WORD kStart = 0x0010, kBack = 0x0020, kLeftThumb = 0x0040, kRightThumb = 0x0080;
constexpr WORD kLeftShoulder = 0x0100, kRightShoulder = 0x0200, kGuide = 0x0400;   // guide: GetStateEx only
constexpr WORD kA = 0x1000, kB = 0x2000, kX = 0x4000, kY = 0x8000;
constexpr int  kMaxControllers = 4;                                                 // XInput's limit
constexpr DWORD kErrorSuccess = 0;

using XInputGetStateFn = DWORD(WINAPI *)(DWORD, XInputState *);

double axis(SHORT v) {
  // -32768..32767 -> -1..1; Y is flipped by the caller (GamepadState: positive is down).
  return std::clamp(static_cast<double>(v) / 32767.0, -1.0, 1.0);
}

class WindowsGamepadBackend final : public GamepadBackend {
public:
  WindowsGamepadBackend() {
    // xinput1_4 (Windows 8+), then the older ones.
    for (const wchar_t *dll : {L"xinput1_4.dll", L"xinput1_3.dll", L"xinput9_1_0.dll"}) {
      m_lib = LoadLibraryW(dll);
      if (m_lib) break;
    }
    if (!m_lib) return;
    // Ordinal 100 is the undocumented XInputGetStateEx, the only call that reports the Guide button.
    auto ex = reinterpret_cast<XInputGetStateFn>(
        reinterpret_cast<void *>(GetProcAddress(m_lib, MAKEINTRESOURCEA(100))));
    auto plain = reinterpret_cast<XInputGetStateFn>(
        reinterpret_cast<void *>(GetProcAddress(m_lib, "XInputGetState")));
    m_getState = ex ? ex : plain;
  }

  ~WindowsGamepadBackend() override {
    if (m_lib) FreeLibrary(m_lib);
  }

  QString name() const override {
    return m_getState ? QStringLiteral("XInput") : QStringLiteral("unsupported (xinput not found)");
  }

  std::vector<GamepadSample> poll() override {
    std::vector<GamepadSample> out;
    if (!m_getState) return out;

    // Querying an empty slot is slow on some drivers, so look for newly plugged pads about once a second.
    const auto now = std::chrono::steady_clock::now();
    const bool scanEmpty = now - m_lastScan >= std::chrono::seconds(1);
    if (scanEmpty) m_lastScan = now;

    for (int i = 0; i < kMaxControllers; ++i) {
      if (!m_connected[i] && !scanEmpty) continue;
      XInputState st{};
      if (m_getState(static_cast<DWORD>(i), &st) != kErrorSuccess) {
        m_connected[i] = false;
        continue;
      }
      m_connected[i] = true;

      GamepadSample s;
      s.info.id = QStringLiteral("xinput:%1").arg(i);
      s.info.name = QStringLiteral("Xbox-compatible controller %1 (XInput)").arg(i + 1);
      s.info.connection = GamepadConnection::Unknown;   // XInput does not say whether it is USB or wireless

      const XInputGamepad &g = st.Gamepad;
      GamepadState &o = s.state;
      o.lx = axis(g.sThumbLX);
      o.ly = -axis(g.sThumbLY);
      o.rx = axis(g.sThumbRX);
      o.ry = -axis(g.sThumbRY);
      o.lt = g.bLeftTrigger / 255.0;
      o.rt = g.bRightTrigger / 255.0;
      auto down = [&g](WORD mask) { return (g.wButtons & mask) != 0; };
      o.a = down(kA);                 o.b = down(kB);
      o.x = down(kX);                 o.y = down(kY);
      o.l1 = down(kLeftShoulder);     o.r1 = down(kRightShoulder);
      o.l3 = down(kLeftThumb);        o.r3 = down(kRightThumb);
      o.start = down(kStart);         o.back = down(kBack);
      o.guide = down(kGuide);
      o.dpadUp = down(kDpadUp);       o.dpadDown = down(kDpadDown);
      o.dpadLeft = down(kDpadLeft);   o.dpadRight = down(kDpadRight);
      out.push_back(std::move(s));
    }
    return out;
  }

private:
  HMODULE m_lib = nullptr;
  XInputGetStateFn m_getState = nullptr;
  bool m_connected[kMaxControllers] = {};
  std::chrono::steady_clock::time_point m_lastScan{};
};

}  // namespace

std::unique_ptr<GamepadBackend> createPlatformGamepadBackend() {
  return std::make_unique<WindowsGamepadBackend>();
}

}  // namespace carla_studio::input

#endif  // _WIN32
