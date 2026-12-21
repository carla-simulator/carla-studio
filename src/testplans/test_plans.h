// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QList>
#include <QStringList>
#include <QString>

// Regional safety-assessment protocol catalogue shown as tabs in the
// Leaderboard page. Pure data, no Qt widgets, so tests can link it.
//
// `detail` holds only parameters stated in the public protocol documents;
// anything not stated there is left out and the viewer is pointed at
// `sourceUrl`.
namespace studio::testplans
{

struct Protocol
{
  QString name;
  QString detail;
};

struct Region
{
  QString id;
  QString label;
  QString sourceUrl;
  QList<Protocol> protocols;
};

// Euro NCAP and NHTSA come first, in their original order, with their
// original protocol names unchanged; further regions are appended.
const QList<Region> &regions();

// Protocol names of one region, in display order.
QStringList protocolNames(const QString &regionId);

}  // namespace studio::testplans
