// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "setup/prereq_probe.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>

namespace carla_studio::setup_wizard {

QString run_shell(const QString &cmd, int timeout_ms) {
  QProcess p;
  p.start("/bin/bash", QStringList() << "-lc" << cmd);
  if (!p.waitForFinished(timeout_ms)) {
    p.kill();
    p.waitForFinished(500);
    return QString();
  }
  return QString::fromLocal8Bit(p.readAllStandardOutput()).trimmed();
}

PrereqResult probe_git() {
  PrereqResult r; r.tool = "git";
  const QString out = run_shell("git --version 2>/dev/null");
  r.ok = !out.isEmpty();
  r.detail = r.ok ? out : QStringLiteral("not found - ") + install_hint("git", "git");
  return r;
}

PrereqResult probe_git_lfs() {
  PrereqResult r; r.tool = "git-lfs";
  const QString out = run_shell("git lfs --version 2>/dev/null");
  r.ok = !out.isEmpty();
  r.detail = r.ok ? out : QStringLiteral("not found - ") + install_hint("git-lfs", "git-lfs");
  return r;
}

PrereqResult probe_ninja() {
  PrereqResult r; r.tool = "ninja";
  const QString out = run_shell("ninja --version 2>/dev/null");
  r.ok = !out.isEmpty();
  r.detail = r.ok ? QStringLiteral("ninja %1").arg(out)
                  : QStringLiteral("not found - ") + install_hint("ninja-build", "ninja");
  return r;
}

PrereqResult probe_cmake() {
  PrereqResult r; r.tool = "cmake";
  const QString out = run_shell("cmake --version 2>/dev/null | head -1");
  r.ok = !out.isEmpty();
  r.detail = r.ok ? out : QStringLiteral("not found - ") + install_hint("cmake", "cmake");
  return r;
}

bool path_has_unreal_editor(const QString &ue_path) {
  if (ue_path.isEmpty()) return false;
  if (QFileInfo(ue_path + "/Engine/Binaries/Linux/UnrealEditor").isExecutable()) return true;
  if (QFileInfo(ue_path + "/Engine/Binaries/Mac/UnrealEditor.app/Contents/MacOS/UnrealEditor")
          .isExecutable()) return true;
  return QFileInfo(ue_path + "/Engine/Binaries/Win64/UnrealEditor.exe").isFile();
}

UnrealVersion read_unreal_version(const QString &ue_path) {
  UnrealVersion v;
  if (ue_path.isEmpty()) return v;
  QFile f(ue_path + "/Engine/Build/Build.version");
  if (!f.open(QIODevice::ReadOnly)) return v;
  const QJsonObject o = QJsonDocument::fromJson(f.readAll()).object();
  v.major  = o.value("MajorVersion").toInt();
  v.minor  = o.value("MinorVersion").toInt();
  v.patch  = o.value("PatchVersion").toInt();
  v.branch = o.value("BranchName").toString();
  return v;
}

bool unreal_version_supported(const UnrealVersion &v) {
  return v.major > 5 || (v.major == 5 && v.minor >= 5);
}

QString install_hint(const QString &apt_pkg, const QString &brew_pkg) {
#ifdef Q_OS_MACOS
  Q_UNUSED(apt_pkg);
  return QStringLiteral("brew install ") + brew_pkg;
#else
  Q_UNUSED(brew_pkg);
  return QStringLiteral("sudo apt install ") + apt_pkg;
#endif
}

}
