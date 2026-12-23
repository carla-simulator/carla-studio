// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "sensors/bandwidth_bar.h"

#include <QColor>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>
#include <QPushButton>
#include <QSizePolicy>
#include <QTimer>
#include <QVBoxLayout>

#include <algorithm>
#include <utility>

namespace studio::sensors {

namespace {

const QColor kWarnColor(0xD9, 0xA1, 0x3A);   // same yellow as the CPU / disk meters
const QColor kCritColor(0xC6, 0x45, 0x45);   // same red as the CPU / disk meters

const QList<QColor> &segmentPalette() {
  static const QList<QColor> p = {
    QColor(0x4E, 0x79, 0xA7), QColor(0xF2, 0x8E, 0x2B), QColor(0x59, 0xA1, 0x4F),
    QColor(0xB0, 0x7A, 0xA1), QColor(0x76, 0xB7, 0xB2), QColor(0xED, 0xC9, 0x48),
    QColor(0x9C, 0x75, 0x5F), QColor(0xFF, 0x9D, 0xA7)};
  return p;
}

QString percentText(double pct) {
  return QString("%1%").arg(pct, 0, 'f', pct >= 100.0 ? 0 : 1);
}

}  // namespace

// Painted bar: segments laid out left to right over the capacity, free space is the track.
class BandwidthStackedBar : public QWidget {
 public:
  struct Segment { double fraction = 0.0; QColor color; };

  explicit BandwidthStackedBar(QWidget *parent = nullptr) : QWidget(parent) {
    setMinimumHeight(14);
    setMaximumHeight(14);
  }
  void setSegments(const QList<Segment> &segments, BandwidthSeverity severity, bool flashOn) {
    m_segments = segments;
    m_severity = severity;
    m_flashOn = flashOn;
    update();
  }

 protected:
  void paintEvent(QPaintEvent *) override {
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing, true);
    const QRectF r = QRectF(rect()).adjusted(0.5, 0.5, -0.5, -0.5);
    p.setPen(Qt::NoPen);
    p.setBrush(palette_().color(QPalette::Mid).lighter(135));
    p.drawRoundedRect(r, 3, 3);

    double x = r.left();
    p.setClipRect(r);
    for (const Segment &s : m_segments) {
      const double w = std::clamp(s.fraction, 0.0, 1.0) * r.width();
      if (w < 0.5) continue;
      p.setBrush(s.color);
      p.drawRect(QRectF(x, r.top(), w, r.height()));
      x += w;
      if (x >= r.right()) break;
    }
    p.setClipping(false);

    QColor border = palette_().color(QPalette::Mid);
    if (m_severity == BandwidthSeverity::Warning) border = kWarnColor;
    if (m_severity == BandwidthSeverity::Critical) border = m_flashOn ? kCritColor : kCritColor.lighter(170);
    p.setBrush(Qt::NoBrush);
    p.setPen(QPen(border, m_severity == BandwidthSeverity::Normal ? 1.0 : 2.0));
    p.drawRoundedRect(r, 3, 3);
  }

 private:
  const QPalette &palette_() const { return QWidget::palette(); }
  QList<Segment> m_segments;
  BandwidthSeverity m_severity = BandwidthSeverity::Normal;
  bool m_flashOn = false;
};

BandwidthBar::BandwidthBar(QWidget *parent) : QWidget(parent) {
  auto *outer = new QVBoxLayout(this);
  outer->setContentsMargins(2, 2, 2, 2);
  outer->setSpacing(3);

  setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Maximum);   // never grab spare dock height

  m_header = new QLabel(this);
  m_header->setTextFormat(Qt::RichText);
  m_header->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
  outer->addWidget(m_header);

  m_bar = new BandwidthStackedBar(this);
  outer->addWidget(m_bar);

  m_rows = new QVBoxLayout();
  m_rows->setContentsMargins(0, 0, 0, 0);
  m_rows->setSpacing(1);
  outer->addLayout(m_rows);

  m_flashTimer = new QTimer(this);
  m_flashTimer->setInterval(450);
  connect(m_flashTimer, &QTimer::timeout, this, [this]() {
    m_flashOn = !m_flashOn;
    refreshStyles();
  });
  setToolTip(tr("Bandwidth taken by each sensor preview, as a share of the link capacity.\n"
                "Normal below 70 %, yellow 70-90 %, red and flashing above 90 %."));
}

void BandwidthBar::setRowsVisible(bool visible) {
  m_rowsVisible = visible;
  setEntries(m_lastEntries);
}

void BandwidthBar::setLinkLabel(const QString &label) {
  m_linkLabel = label.isEmpty() ? QStringLiteral("link") : label;
  setEntries(m_lastEntries);
}

void BandwidthBar::setCapacityMbps(double mbps) {
  m_capacityMbps = mbps > 0.0 ? mbps : 1000.0;
  setEntries(m_lastEntries);
}

QColor BandwidthBar::colorFor(const QString &name) const {
  const int idx = static_cast<int>(m_namesSorted.indexOf(name));
  return segmentPalette().at(std::max(0, idx) % static_cast<int>(segmentPalette().size()));
}

void BandwidthBar::setEntries(const QList<BandwidthEntry> &entries) {
  m_lastEntries = entries;
  QList<BandwidthEntry> visible;
  for (const BandwidthEntry &e : entries)
    if (e.mbps > 0.0 || !e.active) visible.append(e);   // idle text sensors stay hidden

  m_shares = computeBandwidthShares(visible, m_capacityMbps);
  m_totalMbps = totalActiveMbps(visible);
  m_namesSorted.clear();
  for (const BandwidthShare &s : m_shares) m_namesSorted.append(s.name);
  m_namesSorted.sort();

  setVisible(!m_shares.isEmpty());

  // Drop rows for sensors that are gone.
  for (auto it = m_rowByName.begin(); it != m_rowByName.end();) {
    const QString name = it.key();
    const bool still = std::any_of(m_shares.begin(), m_shares.end(),
                                   [&](const BandwidthShare &s) { return s.name == name; });
    if (!still) {
      it.value().widget->deleteLater();
      it = m_rowByName.erase(it);
    } else {
      ++it;
    }
  }

  int pos = 0;
  for (const BandwidthShare &s : std::as_const(m_shares)) {
    Row row = m_rowByName.value(s.name);
    if (!row.widget) {
      row.widget = new QWidget(this);
      auto *lay = new QHBoxLayout(row.widget);
      lay->setContentsMargins(0, 0, 0, 0);
      lay->setSpacing(6);
      row.swatch = new QLabel(row.widget);
      row.swatch->setFixedSize(10, 10);
      row.name = new QLabel(row.widget);
      row.value = new QLabel(row.widget);
      row.value->setAlignment(Qt::AlignRight | Qt::AlignVCenter);
      row.value->setMinimumWidth(150);
      row.button = new QPushButton(row.widget);
      row.button->setFixedHeight(20);
      row.button->setCursor(Qt::PointingHandCursor);
      lay->addWidget(row.swatch);
      lay->addWidget(row.name, 1);
      lay->addWidget(row.value);
      lay->addWidget(row.button);
      const QString name = s.name;
      connect(row.button, &QPushButton::clicked, this, [this, name]() {
        const auto it = m_rowByName.constFind(name);
        if (it != m_rowByName.constEnd()) emit toggleRequested(name, !it->active);
      });
      m_rows->insertWidget(pos, row.widget);
    } else {
      m_rows->removeWidget(row.widget);
      m_rows->insertWidget(pos, row.widget);
    }
    row.widget->setVisible(m_rowsVisible);
    ++pos;

    row.active = s.active;
    row.severity = s.active ? severityForPercent(s.percentOfCapacity) : BandwidthSeverity::Normal;
    row.swatch->setStyleSheet(QString("background:%1; border-radius:2px;")
                                .arg(s.active ? colorFor(s.name).name() : QStringLiteral("#8a8a8a")));
    row.name->setText(s.name);
    row.value->setText(s.active
        ? QString("%1  ·  %2 of link").arg(formatMbps(s.mbps), percentText(s.percentOfCapacity))
        : tr("disabled"));
    row.button->setText(s.active ? tr("Disable") : tr("Enable"));
    row.button->setToolTip(s.active ? tr("Stop this preview and free its bandwidth")
                                    : tr("Start this preview again"));
    m_rowByName.insert(s.name, row);
  }

  refreshStyles();
}

void BandwidthBar::refreshStyles() {
  const double totalPct = m_capacityMbps > 0.0 ? 100.0 * m_totalMbps / m_capacityMbps : 0.0;
  const BandwidthSeverity total = severityForPercent(totalPct);

  bool anyCritical = (total == BandwidthSeverity::Critical);
  for (const BandwidthShare &s : std::as_const(m_shares)) {
    auto it = m_rowByName.find(s.name);
    if (it == m_rowByName.end() || !it->value) continue;
    QString style;
    switch (it->severity) {
      case BandwidthSeverity::Warning:
        style = QString("color:%1; font-weight:600;").arg(kWarnColor.name());
        break;
      case BandwidthSeverity::Critical:
        anyCritical = true;
        style = m_flashOn
            ? QString("color:white; background:%1; font-weight:700; border-radius:3px; padding:0 4px;")
                  .arg(kCritColor.name())
            : QString("color:%1; font-weight:700; padding:0 4px;").arg(kCritColor.name());
        break;
      case BandwidthSeverity::Normal:
        break;
    }
    it->value->setStyleSheet(style);
  }

  QString headerStyle;
  if (total == BandwidthSeverity::Warning)
    headerStyle = QString("color:%1;").arg(kWarnColor.name());
  else if (total == BandwidthSeverity::Critical)
    headerStyle = m_flashOn
        ? QString("color:white; background:%1; border-radius:3px; padding:0 4px;").arg(kCritColor.name())
        : QString("color:%1; padding:0 4px;").arg(kCritColor.name());
  m_header->setStyleSheet(headerStyle);
  m_header->setText(tr("<b>Bandwidth:</b> %1 of %2 %4 &mdash; <b>%3</b>")
                        .arg(formatMbps(m_totalMbps), formatMbps(m_capacityMbps), percentText(totalPct), m_linkLabel.toHtmlEscaped()));

  QList<BandwidthStackedBar::Segment> segs;
  for (const BandwidthShare &s : std::as_const(m_shares)) {
    if (!s.active || s.mbps <= 0.0) continue;
    segs.append({m_capacityMbps > 0.0 ? s.mbps / m_capacityMbps : 0.0, colorFor(s.name)});
  }
  m_bar->setSegments(segs, total, m_flashOn);

  if (anyCritical && !m_flashTimer->isActive()) m_flashTimer->start();
  if (!anyCritical && m_flashTimer->isActive()) { m_flashTimer->stop(); m_flashOn = false; }
}

}  // namespace studio::sensors
