// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QGuiApplication>
#include <QLabel>
#include <QString>
#include <QWidget>

namespace studio::utils {

// Qt3D needs a window with a real graphics surface. On Qt's offscreen / minimal platforms (SSH
// sessions, containers, CI) showing a Qt3DWindow crashes inside the renderer start-up.
inline bool qt3dUsable() {
  const QString p = QGuiApplication::platformName();
  return p != QLatin1String("offscreen") && p != QLatin1String("minimal")
      && p != QLatin1String("minimalegl") && p != QLatin1String("vnc");
}

// Keep `container` (which wraps a Qt3DWindow) from ever being shown when Qt3D is not usable, and
// return a placeholder widget to put in its place; nullptr when the 3D view works normally.
inline QWidget *hideUnusableQt3d(QWidget *container, QWidget *parent) {
  if (qt3dUsable() || !container) return nullptr;
  container->hide();
  auto *ph = new QLabel(QObject::tr("3D view unavailable on this display (%1 platform)")
                            .arg(QGuiApplication::platformName()), parent);
  ph->setAlignment(Qt::AlignCenter);
  ph->setMinimumSize(container->minimumSize());
  ph->setStyleSheet(QStringLiteral("background:#1a1f2c; color:#9aa4b8;"));
  return ph;
}

}  // namespace studio::utils
