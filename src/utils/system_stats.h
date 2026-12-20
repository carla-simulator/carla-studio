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
#include <QPair>
#include <QString>
#include <QtGlobal>

class QProcess;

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

// The network interface that carries traffic to a host, with its byte counters (macOS, Linux, Windows).
struct LinkSample {
  bool    valid = false;
  QString iface;              // "lo0" on macOS, "lo" on Linux for localhost
  bool    loopback = false;   // a loopback interface has no physical link speed
  int     mtu = -1;
  qint64  speedMbps = -1;     // -1 when unknown (loopback, Wi-Fi, no permission)
  quint64 rxBytes = 0;        // counters since boot; on macOS they wrap at 4 GiB
  quint64 txBytes = 0;
};

// Localhost and 127.x / ::1 resolve to the loopback interface, any other address to the interface
// whose IPv4 subnet holds it (Windows: the best route). The speed is looked up once per interface.
LinkSample sampleLink(const QString &host);

// Link speed in Mbit/s from `ifconfig <iface>` (macOS), e.g. "media: autoselect (1000baseT ...)" or
// "(10Gbase-T ...)"; -1 when the media line names no speed.
qint64 parseIfconfigMediaMbps(const QString &text);

// Loopback throughput in Mbit/s, measured once (128 MB over a local TCP connection) and cached: a
// loopback interface has no link speed, so the preview bandwidth bar measures what it can carry.
// -1 when the measurement fails.
double loopbackMbps();

// One process: its parent, executable name, CPU (100 = one core busy, as ps shows it) and memory.
struct PsRow {
  qint64  pid = 0;
  qint64  ppid = 0;
  double  cpuPct = 0;
  double  memPct = 0;
  qint64  rssKib = 0;
  QString name;
};

// Every process on the machine, natively on macOS, Linux and Windows (no ps, no shell). CPU is a
// change over time, so it is 0 on the first call and right from the second.
class ProcessTable {
 public:
  QList<PsRow> sample();

 private:
  QHash<qint64, double> m_prevCpuSec;
  qint64 m_prevMs = 0;
};

// Every process below `root`, depth first, each with its depth (1 = a direct child).
QList<QPair<PsRow, int>> processTreeBelow(qint64 root, const QList<PsRow> &rows);

// One thread of a process: its id, name (may be empty) and CPU (100 = one core busy).
struct ThreadRow {
  qint64  tid = 0;
  QString name;
  double  cpuPct = 0;
};

// The threads of one process, natively on macOS, Linux and Windows, busiest first. CPU is a change
// over time per thread, so it is 0 the first time a process is asked about and right afterwards.
class ThreadTable {
 public:
  QList<ThreadRow> sample(qint64 pid);

 private:
  QHash<qint64, double> m_prevCpuSec;   // by thread id
  QHash<qint64, qint64> m_prevMs;       // by process id
};

// Bytes or rates in both directions: received (in) and sent (out).
struct NetPair { double in = 0; double out = 0; };

// `nettop -P -L 1 -J bytes_in,bytes_out -x` (macOS): "name.pid,bytes_in,bytes_out," -> pid -> in, out.
QHash<qint64, NetPair> parseNettopBytes(const QString &text);

// Network traffic per process in Mbit/s from nettop (macOS), never blocking the caller: nettop runs
// in the background and its result is read on a later call, at most every two seconds. Empty on
// other platforms, where per-process traffic needs root.
class ProcessNetSampler {
 public:
  ProcessNetSampler();
  ~ProcessNetSampler();
  ProcessNetSampler(const ProcessNetSampler &) = delete;
  ProcessNetSampler &operator=(const ProcessNetSampler &) = delete;
  QHash<qint64, NetPair> sampleMbps();   // received and sent, Mbit/s

 private:
  QProcess *m_run = nullptr;            // the nettop now running, if any
  qint64 m_runStartedMs = 0;
  QHash<qint64, NetPair> m_prevBytes;
  qint64 m_prevMs = 0;
  QHash<qint64, NetPair> m_last;
};

}  // namespace carla_studio_stats
