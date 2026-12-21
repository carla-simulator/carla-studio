// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "utils/system_stats.h"

#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QSet>
#include <QStringList>
#include <QThread>

#include <algorithm>

#ifdef Q_OS_MACOS
#include <libproc.h>
#include <mach/mach_time.h>
#include <sys/proc_info.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
#elif !defined(Q_OS_WIN)
#include <unistd.h>
#endif

namespace carla_studio_stats {

QList<qint64> descendantsOf(const QList<qint64> &roots, const QHash<qint64, qint64> &parentOf)
{
  QHash<qint64, QList<qint64>> kids;
  for (auto it = parentOf.constBegin(); it != parentOf.constEnd(); ++it) kids[it.value()].append(it.key());
  QList<qint64> out;
  QSet<qint64> seen;
  QList<qint64> todo = roots;
  while (!todo.isEmpty()) {
    const qint64 pid = todo.takeLast();
    if (pid <= 0 || seen.contains(pid)) continue;
    seen.insert(pid);
    if (parentOf.contains(pid)) out.append(pid);          // only processes that still exist
    todo.append(kids.value(pid));
  }
  return out;
}

bool parseProcStat(const QString &text, qint64 &ppid, double &cpuTicks)
{
  const qsizetype close = text.lastIndexOf(QLatin1Char(')'));   // the name can hold spaces and parentheses
  if (close < 0) return false;
  const QStringList f = text.mid(close + 2).split(' ', Qt::SkipEmptyParts);
  if (f.size() < 13) return false;                         // f[0] is the state; ppid is f[1]; utime f[11], stime f[12]
  ppid = f.at(1).toLongLong();
  cpuTicks = f.at(11).toDouble() + f.at(12).toDouble();
  return true;
}

QHash<qint64, double> parseNvidiaPmon(const QString &text)
{
  // gpu pid type sm mem enc dec ... command ; "-" where a column has nothing
  QHash<qint64, double> out;
  for (const QString &raw : text.split('\n')) {
    const QString line = raw.trimmed();
    if (line.isEmpty() || line.startsWith('#')) continue;
    const QStringList t = line.split(' ', Qt::SkipEmptyParts);
    if (t.size() < 4) continue;
    bool okPid = false, okSm = false;
    const qint64 pid = t.at(1).toLongLong(&okPid);
    const double sm = t.at(3).toDouble(&okSm);
    if (okPid && okSm) out[pid] += sm;
  }
  return out;
}

QHash<qint64, double> parseIoregGpuSeconds(const QString &text)
{
  // Per client, ioreg prints "AppUsage" = ({..."accumulatedGPUTime"=<ns>},...) and then "IOUserClientCreator" = "pid N, name".
  static const QRegularExpression reTime(QStringLiteral("\"accumulatedGPUTime\"=(\\d+)"));
  static const QRegularExpression rePid(QStringLiteral("\"IOUserClientCreator\" = \"pid (\\d+),"));
  QHash<qint64, double> out;
  double pending = 0;
  for (const QString &line : text.split('\n')) {
    if (line.contains(QStringLiteral("\"AppUsage\""))) {
      pending = 0;
      auto it = reTime.globalMatch(line);
      while (it.hasNext()) pending += it.next().captured(1).toDouble() / 1e9;
    } else if (line.contains(QStringLiteral("IOUserClientCreator"))) {
      const auto m = rePid.match(line);
      if (m.hasMatch() && pending > 0) out[m.captured(1).toLongLong()] += pending;
      pending = 0;
    }
  }
  return out;
}

namespace {

QString runShort(const QString &program, const QStringList &args, int timeoutMs = 700)
{
  QProcess p;
  p.start(program, args);
  if (!p.waitForFinished(timeoutMs)) { p.kill(); p.waitForFinished(200); return QString(); }
  return QString::fromLocal8Bit(p.readAllStandardOutput());
}

struct ProcInfo { qint64 ppid = 0; double cpuSec = 0; double memBytes = 0; };

// Every process on the machine: its parent, CPU seconds used so far and resident memory.
QHash<qint64, ProcInfo> readAllProcesses()
{
  QHash<qint64, ProcInfo> all;
#ifdef Q_OS_MACOS
  static const double toSec = [] { mach_timebase_info_data_t tb; mach_timebase_info(&tb); return double(tb.numer) / tb.denom / 1e9; }();
  int bytes = proc_listallpids(nullptr, 0);
  if (bytes <= 0) return all;
  QVector<pid_t> pids(bytes / int(sizeof(pid_t)) + 64);
  bytes = proc_listallpids(pids.data(), int(pids.size()) * int(sizeof(pid_t)));
  const int n = bytes / int(sizeof(pid_t));
  for (int i = 0; i < n; ++i) {
    const pid_t pid = pids[i];
    if (pid <= 0) continue;
    struct proc_bsdshortinfo bsd;
    if (proc_pidinfo(pid, PROC_PIDT_SHORTBSDINFO, 0, &bsd, sizeof(bsd)) != int(sizeof(bsd))) continue;
    ProcInfo pi;
    pi.ppid = bsd.pbsi_ppid;
    rusage_info_current ru;
    if (proc_pid_rusage(pid, RUSAGE_INFO_CURRENT, reinterpret_cast<rusage_info_t *>(&ru)) == 0) {
      pi.cpuSec = double(ru.ri_user_time + ru.ri_system_time) * toSec;
      pi.memBytes = double(ru.ri_phys_footprint);              // what Activity Monitor calls Memory
    }
    all.insert(pid, pi);
  }
#elif defined(Q_OS_WIN)
  // No process readings on Windows yet; the native ones replace this file later in the series.
#else
  static const double hz = double(sysconf(_SC_CLK_TCK));
  static const double page = double(sysconf(_SC_PAGESIZE));
  const QStringList entries = QDir(QStringLiteral("/proc")).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
  for (const QString &e : entries) {
    bool ok = false;
    const qint64 pid = e.toLongLong(&ok);
    if (!ok) continue;
    QFile sf(QStringLiteral("/proc/%1/stat").arg(pid));
    if (!sf.open(QIODevice::ReadOnly)) continue;
    ProcInfo pi;
    double ticks = 0;
    if (!parseProcStat(QString::fromLocal8Bit(sf.readAll()), pi.ppid, ticks)) continue;
    pi.cpuSec = ticks / hz;
    QFile mf(QStringLiteral("/proc/%1/statm").arg(pid));
    if (mf.open(QIODevice::ReadOnly)) {
      const QStringList f = QString::fromLocal8Bit(mf.readAll()).split(' ', Qt::SkipEmptyParts);
      if (f.size() > 1) pi.memBytes = f.at(1).toDouble() * page;
    }
    all.insert(pid, pi);
  }
#endif
  return all;
}

double machineMemGb()
{
#ifdef Q_OS_MACOS
  quint64 mem = 0;
  size_t len = sizeof(mem);
  if (sysctlbyname("hw.memsize", &mem, &len, nullptr, 0) == 0) return double(mem) / 1073741824.0;
  return 0;
#elif defined(Q_OS_WIN)
  return 0;
#else
  QFile f(QStringLiteral("/proc/meminfo"));
  if (!f.open(QIODevice::ReadOnly)) return 0;
  const QString t = QString::fromLocal8Bit(f.readAll());
  static const QRegularExpression re(QStringLiteral("MemTotal:\\s+(\\d+)"));
  const auto m = re.match(t);
  return m.hasMatch() ? m.captured(1).toDouble() / 1048576.0 : 0;
#endif
}

}  // namespace

Usage ProcessSampler::sample(const QList<qint64> &roots)
{
  Usage u;
  u.memTotalGb = machineMemGb();
  const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
  const QHash<qint64, ProcInfo> all = readAllProcesses();
  QHash<qint64, qint64> parentOf;
  for (auto it = all.constBegin(); it != all.constEnd(); ++it) parentOf.insert(it.key(), it.value().ppid);
  const QList<qint64> mine = descendantsOf(roots, parentOf);
  u.processes = int(mine.size());

  // GPU, at most every two seconds, and only when something of ours is running.
  if (!mine.isEmpty() && nowMs - m_gpuMs >= 2000) {
#ifdef Q_OS_MACOS
    const QString text = runShort(QStringLiteral("/usr/sbin/ioreg"), {"-l", "-w0", "-c", "AGXAccelerator"}, 1500);
    if (!text.isEmpty()) m_gpuByPid = parseIoregGpuSeconds(text);
    if (m_gpuName.isEmpty()) m_gpuName = runShort(QStringLiteral("/usr/sbin/sysctl"), {"-n", "machdep.cpu.brand_string"}).trimmed();   // the chip is the GPU
#else
    const QString text = runShort(QStringLiteral("nvidia-smi"), {"pmon", "-c", "1", "-s", "u"});
    m_gpuByPid = parseNvidiaPmon(text);
    if (m_gpuName.isEmpty() && !text.isEmpty())
      m_gpuName = runShort(QStringLiteral("nvidia-smi"), {"--query-gpu=name", "--format=csv,noheader"}).section('\n', 0, 0).trimmed();
#endif
    m_gpuMs = nowMs;
  }
  u.gpuName = m_gpuName;

  const double wallSec = m_prevMs > 0 ? double(nowMs - m_prevMs) / 1000.0 : 0;
  double cpuDelta = 0, gpuDelta = 0;
#ifndef Q_OS_MACOS
  double gpuNow = 0;
#endif
  bool anyGpu = false;
  QHash<qint64, Prev> next;
  for (qint64 pid : mine) {
    const ProcInfo &pi = all.value(pid);
    u.memGb += pi.memBytes / 1073741824.0;
    Prev cur;
    cur.cpuSec = pi.cpuSec;
#ifdef Q_OS_MACOS
    cur.gpuSec = m_gpuByPid.value(pid, 0.0);
    if (m_gpuByPid.contains(pid)) anyGpu = true;
#else
    if (m_gpuByPid.contains(pid)) { gpuNow += m_gpuByPid.value(pid); anyGpu = true; }
#endif
    auto p = m_prev.constFind(pid);
    if (p != m_prev.constEnd()) {
      cpuDelta += std::max(0.0, cur.cpuSec - p->cpuSec);
      gpuDelta += std::max(0.0, cur.gpuSec - p->gpuSec);
    }
    next.insert(pid, cur);
  }
  m_prev = next;
  m_prevMs = nowMs;

  const int ncores = std::max(1, QThread::idealThreadCount());
  if (wallSec > 0.2) {
    u.valid = true;
    u.cores = cpuDelta / wallSec;
    u.cpuPct = std::min(100.0, 100.0 * u.cores / ncores);
#ifdef Q_OS_MACOS
    u.gpuPct = (anyGpu || !mine.isEmpty()) ? std::min(100.0, 100.0 * gpuDelta / wallSec) : 0;   // GPU time used / wall time
#else
    u.gpuPct = anyGpu ? std::min(100.0, gpuNow) : (m_gpuMs > 0 ? 0 : -1);
#endif
  }
  if (u.memTotalGb > 0) u.memPct = std::min(100.0, 100.0 * u.memGb / u.memTotalGb);
  return u;
}

}  // namespace carla_studio_stats
