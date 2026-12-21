// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QString>
#include <QStringList>

namespace carla_studio::setup_wizard {

struct PrereqResult {
  QString tool;
  QString detail;
  bool    ok = false;
};

PrereqResult probe_git();
PrereqResult probe_git_lfs();
PrereqResult probe_ninja();
PrereqResult probe_cmake();
QString      run_shell(const QString &cmd, int timeout_ms = 1500);
bool         path_has_unreal_editor(const QString &ue_path);

// Unreal Engine version read from <ue>/Engine/Build/Build.version.
struct UnrealVersion {
  int     major = 0;
  int     minor = 0;
  int     patch = 0;
  QString branch;
  bool valid() const { return major > 0; }
  QString text() const { return QStringLiteral("%1.%2.%3").arg(major).arg(minor).arg(patch); }
};

UnrealVersion read_unreal_version(const QString &ue_path);

// CARLA's UE5 port supports Unreal 5.5 and every later release (5.8, 5.9, ...).
// There is deliberately no upper bound, so new engine versions work unchanged.
bool         unreal_version_supported(const UnrealVersion &v);

// Package-manager hint for a missing tool: brew on macOS, apt elsewhere.
QString      install_hint(const QString &apt_pkg, const QString &brew_pkg);

}
