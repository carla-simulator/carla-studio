// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "input/gamepad_backend.h"
#include "input/gamepad_evdev.h"

#include <QDir>
#include <QSet>
#include <QStringList>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <linux/input.h>
#include <linux/joystick.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace carla_studio::input {

namespace {

constexpr int kRescanTicks = 60;  // about once a second at 60 Hz
constexpr int kMaxJsDevices = 8;

struct Device {
  Device() = default;
  Device(const Device &) = delete;
  Device &operator=(const Device &) = delete;
  ~Device() {
    if (fd >= 0) ::close(fd);
  }

  int fd = -1;
  bool js = false;
  QString path;
  QString name;
  GamepadConnection connection = GamepadConnection::Unknown;
  EvdevDecoder decoder;
  GamepadState jsState;
};

bool testBit(const unsigned char *bits, std::size_t index) {
  return ((bits[index / 8] >> (index % 8)) & 1) != 0;
}

int eventNumber(const QString &fileName) {
  return fileName.mid(5).toInt();  // "eventNN"
}

class LinuxGamepadBackend final : public GamepadBackend {
public:
  QString name() const override { return QStringLiteral("evdev"); }

  void setMappingOverrides(const QVector<ProfileOverride> &overrides) override {
    overrides_ = overrides;
    devices_.clear();
    rejected_.clear();
    ticks_ = 0;
  }

  std::vector<GamepadSample> poll() override {
    if (ticks_ == 0) rescan();
    ticks_ = (ticks_ + 1) % kRescanTicks;

    std::vector<GamepadSample> out;
    bool lost = false;
    for (auto it = devices_.begin(); it != devices_.end();) {
      Device &dev = **it;
      const bool alive = dev.js ? readJs(dev) : readEvdev(dev);
      if (!alive) {
        it = devices_.erase(it);
        lost = true;
        continue;
      }
      GamepadSample sample;
      sample.info.id = dev.path;
      sample.info.name = dev.name;
      sample.info.connection = dev.connection;
      sample.state = dev.js ? dev.jsState : dev.decoder.state();
      out.push_back(std::move(sample));
      ++it;
    }
    if (lost) ticks_ = 0;
    return out;
  }

private:
  void rescan() {
    const QDir dir(QStringLiteral("/dev/input"));
    QStringList events = dir.entryList(QStringList{QStringLiteral("event*")}, QDir::System);
    std::sort(events.begin(), events.end(), [](const QString &a, const QString &b) {
      return eventNumber(a) < eventNumber(b);
    });

    QSet<QString> present;
    for (const QString &file : events) {
      const QString path = dir.filePath(file);
      present.insert(path);
      if (rejected_.contains(path) || isOpen(path)) continue;
      bool denied = false;
      std::unique_ptr<Device> dev = openEvdev(path, &denied);
      if (dev) {
        devices_.push_back(std::move(dev));
      } else if (!denied) {
        rejected_.insert(path);
      }
    }
    rejected_.intersect(present);

    const bool haveEvdev = std::any_of(devices_.begin(), devices_.end(),
                                       [](const std::unique_ptr<Device> &d) { return !d->js; });
    if (haveEvdev) {
      devices_.erase(std::remove_if(devices_.begin(), devices_.end(),
                                    [](const std::unique_ptr<Device> &d) { return d->js; }),
                     devices_.end());
    } else {
      for (int i = 0; i < kMaxJsDevices; ++i) {
        const QString path = QStringLiteral("/dev/input/js%1").arg(i);
        if (isOpen(path)) continue;
        std::unique_ptr<Device> dev = openJs(path);
        if (dev) devices_.push_back(std::move(dev));
      }
    }
  }

  bool isOpen(const QString &path) const {
    return std::any_of(devices_.begin(), devices_.end(),
                       [&](const std::unique_ptr<Device> &d) { return d->path == path; });
  }

  std::unique_ptr<Device> openEvdev(const QString &path, bool *denied) {
    const QByteArray native = path.toLocal8Bit();
    const int fd = ::open(native.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) {
      if (errno == EACCES || errno == EPERM) *denied = true;
      return nullptr;
    }
    auto dev = std::make_unique<Device>();
    dev->fd = fd;
    dev->path = path;

    EvdevCaps caps;
    unsigned char keyBits[evdev::KeyBits / 8 + 1];
    unsigned char absBits[evdev::AbsBits / 8 + 1];
    std::memset(keyBits, 0, sizeof(keyBits));
    std::memset(absBits, 0, sizeof(absBits));
    ::ioctl(fd, EVIOCGBIT(EV_KEY, sizeof(keyBits)), keyBits);
    ::ioctl(fd, EVIOCGBIT(EV_ABS, sizeof(absBits)), absBits);
    for (std::size_t i = 0; i < evdev::KeyBits; ++i) {
      caps.keys.set(i, testBit(keyBits, i));
    }
    std::vector<std::pair<int, int>> initialAbs;
    for (std::size_t i = 0; i < evdev::AbsBits; ++i) {
      if (!testBit(absBits, i)) continue;
      input_absinfo info;
      std::memset(&info, 0, sizeof(info));
      if (::ioctl(fd, EVIOCGABS(static_cast<unsigned>(i)), &info) < 0) continue;
      caps.abs.set(i);
      caps.range[i].min = info.minimum;
      caps.range[i].max = info.maximum;
      initialAbs.emplace_back(static_cast<int>(i), info.value);
    }
    if (!looksLikeGamepad(caps)) return nullptr;

    char nameBuf[128];
    std::memset(nameBuf, 0, sizeof(nameBuf));
    ::ioctl(fd, EVIOCGNAME(sizeof(nameBuf)), nameBuf);
    input_id id;
    std::memset(&id, 0, sizeof(id));
    ::ioctl(fd, EVIOCGID, &id);

    const GamepadProfile profile = resolveProfile(id.vendor, id.product, caps, overrides_);
    dev->name = !profile.name.isEmpty() ? profile.name
                : (nameBuf[0] != '\0' ? QString::fromLocal8Bit(nameBuf) : QStringLiteral("Gamepad"));
    dev->connection = id.bustype == BUS_BLUETOOTH ? GamepadConnection::Bluetooth
                      : id.bustype == BUS_USB     ? GamepadConnection::Usb
                                                  : GamepadConnection::Unknown;
    dev->decoder = EvdevDecoder(profile, caps.range);
    for (const auto &entry : initialAbs) dev->decoder.setAxisValue(entry.first, entry.second);
    syncKeys(*dev);
    dev->decoder.commit();
    return dev;
  }

  static void syncKeys(Device &dev) {
    unsigned char keyState[evdev::KeyBits / 8 + 1];
    std::memset(keyState, 0, sizeof(keyState));
    if (::ioctl(dev.fd, EVIOCGKEY(sizeof(keyState)), keyState) < 0) return;
    for (std::size_t i = 0; i < evdev::KeyBits; ++i) {
      dev.decoder.setKeyState(static_cast<int>(i), testBit(keyState, i));
    }
  }

  static void resync(Device &dev) {
    for (int code = 0; code < evdev::AbsBits; ++code) {
      input_absinfo info;
      std::memset(&info, 0, sizeof(info));
      if (::ioctl(dev.fd, EVIOCGABS(static_cast<unsigned>(code)), &info) >= 0) {
        dev.decoder.setAxisValue(code, info.value);
      }
    }
    syncKeys(dev);
    dev.decoder.clearResync();
    dev.decoder.commit();
  }

  static bool readEvdev(Device &dev) {
    unsigned char buf[sizeof(input_event) * 32];
    std::vector<RawEvdevEvent> events;
    for (;;) {
      const ssize_t n = ::read(dev.fd, buf, sizeof(buf));
      if (n < 0) {
        if (errno == EINTR) continue;
        if (errno == EAGAIN || errno == EWOULDBLOCK) break;
        return false;
      }
      if (n == 0) return false;
      events.clear();
      parseInputEvents(buf, static_cast<std::size_t>(n), sizeof(input_event), events);
      for (const RawEvdevEvent &ev : events) dev.decoder.feed(ev);
      if (dev.decoder.needsResync()) resync(dev);
    }
    return true;
  }

  std::unique_ptr<Device> openJs(const QString &path) {
    const QByteArray native = path.toLocal8Bit();
    const int fd = ::open(native.constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
    if (fd < 0) return nullptr;
    auto dev = std::make_unique<Device>();
    dev->fd = fd;
    dev->js = true;
    dev->path = path;
    char nameBuf[128];
    std::memset(nameBuf, 0, sizeof(nameBuf));
    if (::ioctl(fd, JSIOCGNAME(sizeof(nameBuf)), nameBuf) >= 0 && nameBuf[0] != '\0') {
      dev->name = QString::fromLocal8Bit(nameBuf);
    } else {
      dev->name = QStringLiteral("Generic Gamepad");
    }
    const QString lower = dev->name.toLower();
    if (lower.contains(QStringLiteral("bluetooth")) || lower.contains(QStringLiteral("wireless"))) {
      dev->connection = GamepadConnection::Bluetooth;
    }
    return dev;
  }

  static bool readJs(Device &dev) {
    js_event event;
    for (;;) {
      const ssize_t n = ::read(dev.fd, &event, sizeof(event));
      if (n == static_cast<ssize_t>(sizeof(event))) {
        applyJsEvent(dev.jsState, event.type, event.number, event.value);
        continue;
      }
      if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK)) return true;
      if (n < 0 && errno == EINTR) continue;
      return false;
    }
  }

  std::vector<std::unique_ptr<Device>> devices_;
  QSet<QString> rejected_;
  QVector<ProfileOverride> overrides_;
  int ticks_ = 0;
};

}  // namespace

std::unique_ptr<GamepadBackend> createPlatformGamepadBackend() {
  return std::make_unique<LinuxGamepadBackend>();
}

}  // namespace carla_studio::input
