// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Progress read off the build's own output: ninja and Unreal's build tool both print "[done/total] what".

#pragma once

#include <QRegularExpression>
#include <QString>

namespace carla_studio::setup_wizard {

struct BuildProgress {
  int     done = 0;
  int     total = 0;
  bool    unreal = false;   // Unreal's build tool (the long step), as opposed to ninja's own counter
  QString what;             // the part after the counter, shortened
  bool    valid() const { return total > 0 && done >= 0 && done <= total; }
};

inline BuildProgress parseBuildProgress(const QString &line)
{
  static const QRegularExpression re(R"(^\[(\d+)/(\d+)\]\s+(.*)$)");
  static const QRegularExpression unrealKind(R"(^(Compile|Link|Generate|WriteMetadata|Copy|Cook|Package)\b.*(\[Apple\]|\[Linux\]|\[Windows\]|\[NoUba\]))");
  BuildProgress p;
  const auto m = re.match(line.trimmed());
  if (!m.hasMatch()) return p;
  p.done = m.captured(1).toInt();
  p.total = m.captured(2).toInt();
  QString rest = m.captured(3).trimmed();
  p.unreal = unrealKind.match(rest).hasMatch();
  if (rest.size() > 70) rest = rest.left(67) + QStringLiteral("...");
  p.what = rest;
  return p;
}

// "1h 05m", "7m", "40s": for the elapsed and remaining time.
inline QString formatDuration(qint64 seconds)
{
  if (seconds < 0) return QStringLiteral("-");
  const qint64 h = seconds / 3600, m = (seconds % 3600) / 60, s = seconds % 60;
  if (h > 0) return QStringLiteral("%1h %2m").arg(h).arg(m, 2, 10, QChar('0'));
  if (m > 0) return QStringLiteral("%1m").arg(m);
  return QStringLiteral("%1s").arg(s);
}

}  // namespace carla_studio::setup_wizard
