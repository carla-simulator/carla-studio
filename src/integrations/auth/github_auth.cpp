// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "integrations/auth/github_auth.h"

#include <QByteArray>
#include <QSettings>

namespace carla_studio::integrations::auth {

namespace { constexpr const char *kKey = "github/token"; }

QString github_token() {
  const QString env = QString::fromLocal8Bit(qgetenv("GITHUB_TOKEN")).trimmed();
  if (!env.isEmpty()) return env;
  QSettings s;
  return QString::fromUtf8(QByteArray::fromBase64(s.value(kKey).toByteArray()));
}

void save_github_token(const QString &token) {
  QSettings s;
  if (token.isEmpty()) s.remove(kKey);
  else s.setValue(kKey, token.toUtf8().toBase64());
}

bool has_github_token() { return !github_token().isEmpty(); }

}
