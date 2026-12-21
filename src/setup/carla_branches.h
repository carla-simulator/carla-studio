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

namespace studio::setup {

// Branches of carla-simulator/carla that "Build from source" may clone, per platform.
//
//  Linux / Windows: what the organisation's CI builds. The UE5 workflows run on `ue5-dev`;
//                   `1.0` is the release tag (UE 5.8, content branch ue58-dev-carla). The UE4 lines
//                   (master, dev) are not offered.
//  macOS:           exactly one branch: `1.0` (Unreal Engine 5.8). Studio embeds part of the macOS port
//                   for the time being and applies it while building, so end users can try CARLA on a
//                   Mac quickly (src/patches/macos, setup/patch_apply.h). `1.0` also has the navigation
//                   agents.
inline QStringList supportedCarlaBranches() {
#if defined(Q_OS_MACOS)
  return {QStringLiteral("1.0")};
#else
  return {QStringLiteral("1.0"), QStringLiteral("ue5-dev")};
#endif
}

inline QString defaultCarlaBranch() { return supportedCarlaBranches().first(); }

// macOS accepts only its one branch. Linux and Windows also take any other branch or tag
// (a future release), so only macOS is restricted.
inline bool carlaBranchAllowed(const QString &branch) {
#if defined(Q_OS_MACOS)
  return supportedCarlaBranches().contains(branch);
#else
  return !branch.trimmed().isEmpty();
#endif
}

inline bool carlaBranchEditable() {
#if defined(Q_OS_MACOS)
  return false;
#else
  return true;
#endif
}

}  // namespace studio::setup
