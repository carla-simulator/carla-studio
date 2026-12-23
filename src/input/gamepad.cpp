// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "input/gamepad.h"

#include <QFile>

namespace carla_studio::input {

GamepadManager::GamepadManager(QObject *parent)
    : GamepadManager(createPlatformGamepadBackend(), parent) {}

GamepadManager::GamepadManager(std::unique_ptr<GamepadBackend> backend, QObject *parent)
    : QObject(parent), backend_(std::move(backend)), timer_(this) {
  connect(&timer_, &QTimer::timeout, this, &GamepadManager::pollOnce);
  reloadMappings();
}

GamepadManager::~GamepadManager() = default;

void GamepadManager::start(int intervalMs) {
  timer_.start(intervalMs);
  pollOnce();
}

void GamepadManager::stop() { timer_.stop(); }

QString GamepadManager::backendName() const {
  return backend_ ? backend_->name() : QStringLiteral("none");
}

QStringList GamepadManager::deviceNames() const {
  QStringList names;
  for (const GamepadDeviceInfo &info : devices_) names.append(info.name);
  return names;
}

GamepadState GamepadManager::state(int index) const {
  return (index >= 0 && index < states_.size()) ? states_.at(index) : GamepadState{};
}

bool GamepadManager::reloadMappings() {
  mappingError_.clear();
  if (!backend_) return true;
  QFile file(defaultMappingFilePath());
  if (!file.exists()) {
    backend_->setMappingOverrides({});
    return true;
  }
  if (!file.open(QIODevice::ReadOnly)) {
    mappingError_ = file.errorString();
    return false;
  }
  QVector<ProfileOverride> overrides;
  if (!parseMappingOverrides(file.readAll(), &overrides, &mappingError_)) {
    backend_->setMappingOverrides({});
    return false;
  }
  backend_->setMappingOverrides(overrides);
  return true;
}

void GamepadManager::pollOnce() {
  if (!backend_) return;
  const std::vector<GamepadSample> samples = backend_->poll();

  QVector<GamepadDeviceInfo> infos;
  QVector<GamepadState> states;
  for (const GamepadSample &sample : samples) {
    infos.append(sample.info);
    states.append(applyDeadZones(sample.state, config_));
  }

  bool devicesDiffer = infos.size() != devices_.size();
  for (int i = 0; !devicesDiffer && i < infos.size(); ++i) {
    devicesDiffer = infos.at(i).id != devices_.at(i).id || infos.at(i).name != devices_.at(i).name;
  }

  const QVector<GamepadState> previous = states_;
  devices_ = infos;
  states_ = states;
  if (devicesDiffer) emit devicesChanged(deviceNames());
  for (int i = 0; i < states_.size(); ++i) {
    if (devicesDiffer || i >= previous.size() || !(previous.at(i) == states_.at(i))) {
      emit stateChanged(i, states_.at(i));
    }
  }
}

}  // namespace carla_studio::input
