// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "sensors/bandwidth_shares.h"

#include <algorithm>

namespace studio::sensors {

double totalActiveMbps(const QList<BandwidthEntry> &entries) {
  double total = 0.0;
  for (const BandwidthEntry &e : entries)
    if (e.active && e.mbps > 0.0) total += e.mbps;
  return total;
}

BandwidthSeverity severityForPercent(double percentOfCapacity) {
  if (percentOfCapacity > 90.0) return BandwidthSeverity::Critical;
  if (percentOfCapacity >= 70.0) return BandwidthSeverity::Warning;
  return BandwidthSeverity::Normal;
}

QList<BandwidthShare> computeBandwidthShares(const QList<BandwidthEntry> &entries,
                                             double capacityMbps) {
  const double total = totalActiveMbps(entries);
  QList<BandwidthShare> shares;
  shares.reserve(entries.size());
  for (const BandwidthEntry &e : entries) {
    BandwidthShare s;
    s.name = e.name;
    s.active = e.active;
    s.mbps = (e.active && e.mbps > 0.0) ? e.mbps : 0.0;
    s.percentOfTotal = (total > 0.0) ? 100.0 * s.mbps / total : 0.0;
    s.percentOfCapacity = (capacityMbps > 0.0) ? 100.0 * s.mbps / capacityMbps : 0.0;
    shares.append(s);
  }
  std::stable_sort(shares.begin(), shares.end(), [](const BandwidthShare &a, const BandwidthShare &b) {
    if (a.active != b.active) return a.active;                 // active rows first
    if (a.mbps != b.mbps) return a.mbps > b.mbps;
    return a.name < b.name;
  });
  return shares;
}

QString formatMbps(double mbps) {
  if (mbps >= 1000.0) return QString("%1 Gbps").arg(mbps / 1000.0, 0, 'f', 2);
  return QString("%1 Mbps").arg(mbps, 0, 'f', 1);
}

}  // namespace studio::sensors
