// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QString>

namespace studio::setup {

enum class PatchResult {
  Applied,         // the patch was applied now
  AlreadyApplied,  // the tree already has it; nothing was changed
  DoesNotApply,    // the tree is not what the patch was made for; nothing was changed
  Error,           // no git, unreadable file, ... ; nothing was changed
};

// Applies a unified diff (plain or git-format, paths with a/ b/ prefixes) to `dir` with `git apply`.
// Idempotent: it first checks whether the patch is already there (reverse check) and only then tries
// a forward check, so a tree is never left half patched. `detail` receives a short explanation.
PatchResult applyPatchFile(const QString &patchFile, const QString &dir, QString *detail = nullptr);

// Same, for a patch embedded in the binary as a Qt resource (":/patches/...").
PatchResult applyEmbeddedPatch(const QString &resourcePath, const QString &dir, QString *detail = nullptr);

}  // namespace studio::setup
