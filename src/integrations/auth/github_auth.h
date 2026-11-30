// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QString>

// GitHub token kept in Studio's config (QSettings), next to the Hugging Face one. The
// GITHUB_TOKEN environment variable still wins when it is set.
namespace carla_studio::integrations::auth {

QString github_token();
void    save_github_token(const QString &token);
bool    has_github_token();

}
