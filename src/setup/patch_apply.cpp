// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "setup/patch_apply.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcess>
#include <QStandardPaths>
#include <QTemporaryFile>

namespace studio::setup {

namespace {

// Runs `git apply` in `dir` with the given arguments. Returns the exit code, or -1 when it cannot run.
// (`patch --dry-run -R` on macOS reports success on an unpatched tree, so it cannot tell "already
// applied" from "not applied"; `git apply --check` can, and git is a Studio prerequisite anyway.)
int runGitApply(const QString &git, const QString &dir, const QStringList &args, QString *output) {
  QProcess p;
  p.setWorkingDirectory(dir);
  p.start(git, QStringList{QStringLiteral("apply"), QStringLiteral("--whitespace=nowarn")} + args);
  if (!p.waitForFinished(120000)) { p.kill(); return -1; }
  if (output) *output = QString::fromLocal8Bit(p.readAllStandardOutput() + p.readAllStandardError()).trimmed();
  return p.exitStatus() == QProcess::NormalExit ? p.exitCode() : -1;
}

}  // namespace

PatchResult applyPatchFile(const QString &patchFile, const QString &dir, QString *detail) {
  auto say = [&](const QString &m) { if (detail) *detail = m; };
  if (!QFileInfo(patchFile).isFile()) { say(QStringLiteral("patch file not found: ") + patchFile); return PatchResult::Error; }
  if (!QFileInfo(dir).isDir()) { say(QStringLiteral("directory not found: ") + dir); return PatchResult::Error; }
  const QString git = QStandardPaths::findExecutable(QStringLiteral("git"));
  if (git.isEmpty()) { say(QStringLiteral("git is not installed")); return PatchResult::Error; }

  QString out;
  // Already applied? The reverse check succeeds exactly when every hunk is present.
  if (runGitApply(git, dir, {QStringLiteral("--check"), QStringLiteral("-R"), patchFile}, &out) == 0) {
    say(QStringLiteral("already applied"));
    return PatchResult::AlreadyApplied;
  }
  if (runGitApply(git, dir, {QStringLiteral("--check"), patchFile}, &out) != 0) {
    say(QStringLiteral("does not apply to this tree: ") + out.left(400));
    return PatchResult::DoesNotApply;
  }
  // git apply is all-or-nothing: a patch that passed --check either applies completely or not at all.
  if (runGitApply(git, dir, {patchFile}, &out) != 0) {
    say(QStringLiteral("apply failed after a clean check: ") + out.left(400));
    return PatchResult::Error;
  }
  say(QStringLiteral("applied"));
  return PatchResult::Applied;
}

PatchResult applyEmbeddedPatch(const QString &resourcePath, const QString &dir, QString *detail) {
  QFile res(resourcePath);
  if (!res.open(QIODevice::ReadOnly)) {
    if (detail) *detail = QStringLiteral("embedded patch missing: ") + resourcePath;
    return PatchResult::Error;
  }
  QTemporaryFile tmp(QDir::tempPath() + QStringLiteral("/carla-studio-patch-XXXXXX.patch"));
  if (!tmp.open()) {
    if (detail) *detail = QStringLiteral("cannot write a temporary patch file");
    return PatchResult::Error;
  }
  tmp.write(res.readAll());
  tmp.flush();
  return applyPatchFile(tmp.fileName(), dir, detail);
}

}  // namespace studio::setup
