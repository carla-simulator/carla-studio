// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QList>
#include <QString>

namespace studio::sensors {

struct BandwidthEntry {
  QString name;
  double  mbps = 0.0;
  bool    active = false;  // false: preview stopped (e.g. disabled from the bar)
};

struct BandwidthShare {
  QString name;
  double  mbps = 0.0;
  double  percentOfCapacity = 0.0;  // of the link capacity (can exceed 100)
  double  percentOfTotal = 0.0;     // of what all active previews take together, 0..100
  bool    active = false;
};

enum class BandwidthSeverity { Normal, Warning, Critical };

// Below 70 % normal text, 70..90 % warning (yellow), above 90 % critical (red, flashing).
BandwidthSeverity severityForPercent(double percentOfCapacity);

// Shares for every entry. Only active previews count. Sorted by Mbps (largest first), then by
// name; inactive rows follow with 0 %. capacityMbps <= 0 yields 0 % of capacity.
QList<BandwidthShare> computeBandwidthShares(const QList<BandwidthEntry> &entries,
                                             double capacityMbps);

double totalActiveMbps(const QList<BandwidthEntry> &entries);

// "662.6 Mbps" below 1 Gbps, "1.24 Gbps" above.
QString formatMbps(double mbps);

}  // namespace studio::sensors
