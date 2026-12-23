// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// CPU, memory and GPU used by chosen processes and everything they started (not the whole machine),
// on macOS and Linux.

#pragma once

#include <QHash>
#include <QList>
#include <QString>
#include <QtGlobal>

namespace carla_studio_stats {

// What a set of processes, plus every process they started, uses right now.
struct Usage {
  bool    valid = false;     // false until there are two samples (CPU is a change over time)
  int     processes = 0;     // how many processes were counted
  double  cores = 0;         // CPU in cores kept busy (2.0 = two cores flat out)
  double  cpuPct = 0;        // the same as a share of the whole machine's cores
  double  memGb = 0;         // resident memory
  double  memPct = 0;        // as a share of the machine's RAM
  double  memTotalGb = 0;
  double  gpuPct = -1;       // -1 when this platform cannot attribute GPU use to a process
  QString gpuName;
};

class ProcessSampler {
 public:
  // Call about once a second with the root pids; the roots' descendants are found each time.
  Usage sample(const QList<qint64> &roots);

 private:
  struct Prev { double cpuSec = 0; double gpuSec = 0; };
  QHash<qint64, Prev> m_prev;
  qint64  m_prevMs = 0;
  qint64  m_gpuMs = 0;                 // the GPU is asked at most every two seconds (it costs a process)
  QHash<qint64, double> m_gpuByPid;    // macOS: GPU seconds used so far; Linux: percent right now
  QString m_gpuName;
};

// Every root and each process below it, given each process's parent. Pure, so it can be tested.
QList<qint64> descendantsOf(const QList<qint64> &roots, const QHash<qint64, qint64> &parentOf);

// Parsers, public so they can be tested without the hardware.
bool parseProcStat(const QString &text, qint64 &ppid, double &cpuTicks);                // /proc/<pid>/stat
QHash<qint64, double> parseNvidiaPmon(const QString &text);                             // `nvidia-smi pmon`: pid -> sm %
QHash<qint64, double> parseIoregGpuSeconds(const QString &text);                        // Apple GPU: pid -> seconds used

}  // namespace carla_studio_stats
