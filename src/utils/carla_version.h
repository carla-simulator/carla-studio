// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QString>

namespace studio::utils {

// LibCarla warns "Version mismatch" whenever the client and simulator version strings differ,
// including a client built from source ("1.0-169e5b6c7", git describe) against a release
// simulator ("1.0"). The same release before the first '-' is compatible.
inline bool sameCarlaRelease(const QString &client, const QString &simulator) {
  const QString c = client.trimmed().section(QLatin1Char('-'), 0, 0);
  const QString s = simulator.trimmed().section(QLatin1Char('-'), 0, 0);
  return !c.isEmpty() && c == s;
}

}  // namespace studio::utils
