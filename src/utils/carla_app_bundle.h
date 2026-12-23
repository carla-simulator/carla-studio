// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QDir>
#include <QFileInfo>
#include <QString>
#include <QStringList>

namespace studio::utils {

// On macOS CARLA_ROOT may point straight at the simulator bundle (".../CarlaUnreal-Mac-Shipping.app").
// Returns the executable inside it (Contents/MacOS/<name>), or an empty string when `path` is not an
// app bundle or has no executable. The bundle's own name is preferred; otherwise the only executable.
inline QString macAppExecutable(const QString &path) {
  QString p = path.trimmed();
  while (p.size() > 1 && p.endsWith(QLatin1Char('/'))) p.chop(1);
  if (!p.endsWith(QLatin1String(".app"), Qt::CaseInsensitive) || !QFileInfo(p).isDir()) return {};

  const QDir macos(p + QStringLiteral("/Contents/MacOS"));
  if (!macos.exists()) return {};
  const QString base = QFileInfo(p).completeBaseName();
  if (QFileInfo(macos.filePath(base)).isFile()) return macos.filePath(base);

  const QStringList files = macos.entryList(QDir::Files | QDir::Executable, QDir::Name);
  // A bundle that wraps the game usually holds one executable; take a Carla* one if there are several.
  for (const QString &f : files)
    if (f.startsWith(QLatin1String("Carla"), Qt::CaseInsensitive)) return macos.filePath(f);
  return files.size() == 1 ? macos.filePath(files.first()) : QString();
}

}  // namespace studio::utils
