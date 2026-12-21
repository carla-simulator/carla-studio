// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
#pragma once

#include "input/gamepad_backend.h"
#include "input/gamepad_state.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QTimer>
#include <QVector>

#include <memory>

namespace carla_studio::input {

// Enumerates controllers, handles hotplug and polls them at ~60 Hz. State is
// normalised (sticks -1..1, triggers 0..1) with the configured dead zones.
class GamepadManager : public QObject {
  Q_OBJECT

public:
  explicit GamepadManager(QObject *parent = nullptr);
  GamepadManager(std::unique_ptr<GamepadBackend> backend, QObject *parent = nullptr);
  ~GamepadManager() override;

  void start(int intervalMs = 16);
  void stop();
  void pollOnce();

  QString backendName() const;
  int deviceCount() const { return static_cast<int>(devices_.size()); }
  QVector<GamepadDeviceInfo> devices() const { return devices_; }
  QStringList deviceNames() const;
  GamepadState state(int index = 0) const;

  GamepadConfig config() const { return config_; }
  void setConfig(const GamepadConfig &config) { config_ = config; }

  // Re-reads ~/.config/carla-studio/gamepad_mappings.json (or the path in
  // CARLA_STUDIO_GAMEPAD_MAPPINGS). Returns false and sets lastMappingError()
  // when the file exists but is invalid.
  bool reloadMappings();
  QString lastMappingError() const { return mappingError_; }

signals:
  void devicesChanged(const QStringList &names);
  void stateChanged(int index, const carla_studio::input::GamepadState &state);

private:
  std::unique_ptr<GamepadBackend> backend_;
  QTimer timer_;
  QVector<GamepadDeviceInfo> devices_;
  QVector<GamepadState> states_;
  GamepadConfig config_;
  QString mappingError_;
};

}  // namespace carla_studio::input
