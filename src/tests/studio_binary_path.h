// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QCoreApplication>
#include <QFileInfo>
#include <QString>

// Where the tests find the carla-studio executable. Normally it sits next to
// the test binary; on macOS it lives inside the carla-studio.app bundle.
inline QString studioBinaryPath() {
  const QString dir = QCoreApplication::applicationDirPath();
  const QString plain = dir + "/carla-studio";
  if (QFileInfo(plain).isExecutable()) return plain;
  const QString bundled = dir + "/carla-studio.app/Contents/MacOS/carla-studio";
  if (QFileInfo(bundled).isExecutable()) return bundled;
  return plain;
}
