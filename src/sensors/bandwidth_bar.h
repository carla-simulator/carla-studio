// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QStringList>
#include <QWidget>

#include "sensors/bandwidth_shares.h"

class QHBoxLayout;
class QLabel;
class QPushButton;
class QTimer;
class QVBoxLayout;

namespace studio::sensors {

class BandwidthStackedBar;

// Bandwidth bar for the sensor preview window: one coloured segment per active preview
// (width = its share of the link capacity) and a row per sensor with its Mbps, its percentage
// and a one-click Disable / Enable button. Percentages below 70 % use the normal text colour,
// 70..90 % are yellow, above 90 % are red and flash.
class BandwidthBar : public QWidget {
  Q_OBJECT
 public:
  explicit BandwidthBar(QWidget *parent = nullptr);

  void setCapacityMbps(double mbps);
  double capacityMbps() const { return m_capacityMbps; }
  // What the capacity is, shown after it: "link" by default, e.g. "loopback (measured)" or "en0".
  void setLinkLabel(const QString &label);
  // Hide the per-sensor rows and keep only the header and the stacked bar (default: shown).
  void setRowsVisible(bool visible);
  void setEntries(const QList<BandwidthEntry> &entries);

 signals:
  // enable == true: the user wants the preview running again; false: stop it now.
  void toggleRequested(const QString &name, bool enable);

 private:
  struct Row {
    QWidget     *widget = nullptr;
    QLabel      *swatch = nullptr;
    QLabel      *name = nullptr;
    QLabel      *value = nullptr;
    QPushButton *button = nullptr;
    BandwidthSeverity severity = BandwidthSeverity::Normal;
    bool active = false;
  };

  void refreshStyles();
  QColor colorFor(const QString &name) const;

  QLabel               *m_header = nullptr;
  BandwidthStackedBar  *m_bar = nullptr;
  QVBoxLayout          *m_rows = nullptr;
  QTimer               *m_flashTimer = nullptr;
  QHash<QString, Row>   m_rowByName;
  QList<BandwidthEntry> m_lastEntries;
  QList<BandwidthShare> m_shares;
  QStringList           m_namesSorted;
  double                m_capacityMbps = 1000.0;
  QString               m_linkLabel = QStringLiteral("link");
  bool                  m_rowsVisible = true;
  double                m_totalMbps = 0.0;
  bool                  m_flashOn = false;
};

}  // namespace studio::sensors
