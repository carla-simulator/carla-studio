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
#include <cstring>
#include <chrono>
#include <functional>
#include <thread>
#include <vector>

#ifdef Q_OS_WIN
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <windows.h>
#include <iphlpapi.h>
#include <psapi.h>
#include <tlhelp32.h>
#else
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

#ifdef Q_OS_MACOS
#include <libproc.h>
#include <mach/mach_time.h>
#include <sys/proc_info.h>
#include <sys/resource.h>
#include <sys/sysctl.h>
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

struct ProcInfo { qint64 ppid = 0; double cpuSec = 0; double memBytes = 0; QString name; };

// Every process on the machine: its parent, name, CPU seconds used so far and resident memory.
QHash<qint64, ProcInfo> readAllProcesses()
{
  QHash<qint64, ProcInfo> all;
#if defined(Q_OS_MACOS)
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
    char name[2 * MAXCOMLEN + 1] = {};
    if (proc_name(pid, name, sizeof(name)) > 0) pi.name = QString::fromUtf8(name);
    rusage_info_current ru;
    if (proc_pid_rusage(pid, RUSAGE_INFO_CURRENT, reinterpret_cast<rusage_info_t *>(&ru)) == 0) {
      pi.cpuSec = double(ru.ri_user_time + ru.ri_system_time) * toSec;
      pi.memBytes = double(ru.ri_phys_footprint);              // what Activity Monitor calls Memory
    }
    all.insert(pid, pi);
  }
#elif defined(Q_OS_WIN)
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPPROCESS, 0);
  if (snap == INVALID_HANDLE_VALUE) return all;
  PROCESSENTRY32W pe {};
  pe.dwSize = sizeof(pe);
  for (BOOL more = Process32FirstW(snap, &pe); more; more = Process32NextW(snap, &pe)) {
    ProcInfo pi;
    pi.ppid = qint64(pe.th32ParentProcessID);
    pi.name = QString::fromWCharArray(pe.szExeFile);
    if (HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pe.th32ProcessID)) {
      FILETIME created, exited, kernel, user;
      if (GetProcessTimes(h, &created, &exited, &kernel, &user)) {
        const auto toSec = [](const FILETIME &f) {
          return double((quint64(f.dwHighDateTime) << 32) | f.dwLowDateTime) / 1e7;   // 100 ns units
        };
        pi.cpuSec = toSec(kernel) + toSec(user);
      }
      PROCESS_MEMORY_COUNTERS pmc {};
      if (GetProcessMemoryInfo(h, &pmc, sizeof(pmc))) pi.memBytes = double(pmc.WorkingSetSize);
      CloseHandle(h);
    }
    all.insert(qint64(pe.th32ProcessID), pi);
  }
  CloseHandle(snap);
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
    QFile cf(QStringLiteral("/proc/%1/comm").arg(pid));
    if (cf.open(QIODevice::ReadOnly)) pi.name = QString::fromLocal8Bit(cf.readAll()).trimmed();
    all.insert(pid, pi);
  }
#endif
  return all;
}

double machineMemGb()
{
#if defined(Q_OS_MACOS)
  quint64 mem = 0;
  size_t len = sizeof(mem);
  if (sysctlbyname("hw.memsize", &mem, &len, nullptr, 0) == 0) return double(mem) / 1073741824.0;
  return 0;
#elif defined(Q_OS_WIN)
  MEMORYSTATUSEX ms {};
  ms.dwLength = sizeof(ms);
  return GlobalMemoryStatusEx(&ms) ? double(ms.ullTotalPhys) / 1073741824.0 : 0;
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


qint64 parseIfconfigMediaMbps(const QString &text)
{
  static const QRegularExpression re(QStringLiteral("media:[^\\n]*\\((\\d+)([GM]?)base"),
                                     QRegularExpression::CaseInsensitiveOption);
  const QRegularExpressionMatch m = re.match(text);
  if (!m.hasMatch()) return -1;
  const qint64 n = m.captured(1).toLongLong();
  return m.captured(2).compare(QStringLiteral("G"), Qt::CaseInsensitive) == 0 ? n * 1000 : n;
}

double loopbackMbps()
{
  static const double measured = [] {
#ifdef Q_OS_WIN
    using Sock = SOCKET;
    const Sock kBad = INVALID_SOCKET;
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) return -1.0;
    auto closeSock = [](Sock s) { closesocket(s); };
#else
    using Sock = int;
    const Sock kBad = -1;
    auto closeSock = [](Sock s) { ::close(s); };
#endif
    constexpr qint64 kTotal = 128LL * 1024 * 1024;
    constexpr int kChunk = 256 * 1024;
    Sock listener = ::socket(AF_INET, SOCK_STREAM, 0);
    if (listener == kBad) return -1.0;
    sockaddr_in addr {};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    addr.sin_port = 0;
    socklen_t len = sizeof(addr);
    if (::bind(listener, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0 || ::listen(listener, 1) != 0
        || ::getsockname(listener, reinterpret_cast<sockaddr *>(&addr), &len) != 0) {
      closeSock(listener);
      return -1.0;
    }
    Sock sender = ::socket(AF_INET, SOCK_STREAM, 0);
    if (sender == kBad || ::connect(sender, reinterpret_cast<sockaddr *>(&addr), sizeof(addr)) != 0) {
      if (sender != kBad) closeSock(sender);
      closeSock(listener);
      return -1.0;
    }
    Sock receiver = ::accept(listener, nullptr, nullptr);
    closeSock(listener);
    if (receiver == kBad) { closeSock(sender); return -1.0; }

    qint64 received = 0;
    std::thread reader([&] {
      std::vector<char> buf(kChunk);
      while (received < kTotal) {
        const auto n = ::recv(receiver, buf.data(), kChunk, 0);
        if (n <= 0) break;
        received += n;
      }
    });
    const std::vector<char> data(kChunk, 'x');
    const auto start = std::chrono::steady_clock::now();
    for (qint64 sent = 0; sent < kTotal;) {
      const auto n = ::send(sender, data.data(), kChunk, 0);
      if (n <= 0) break;
      sent += n;
    }
    reader.join();
    const double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
    closeSock(sender);
    closeSock(receiver);
    return received == kTotal && sec > 0 ? double(received) * 8.0 / sec / 1e6 : -1.0;
  }();
  return measured;
}

namespace {

bool isLocalHost(const QString &host)
{
  const QString h = host.trimmed().toLower();
  return h.isEmpty() || h == QLatin1String("localhost") || h.startsWith(QLatin1String("127."))
         || h == QLatin1String("::1");
}

#ifndef Q_OS_WIN
int interfaceMtu(const QByteArray &name)
{
  const int fd = ::socket(AF_INET, SOCK_DGRAM, 0);
  if (fd < 0) return -1;
  struct ifreq req {};
  ::strncpy(req.ifr_name, name.constData(), IFNAMSIZ - 1);
  const int mtu = ::ioctl(fd, SIOCGIFMTU, &req) == 0 ? req.ifr_mtu : -1;
  ::close(fd);
  return mtu;
}

qint64 interfaceSpeedMbps(const QString &iface)
{
  static QHash<QString, qint64> cache;
  if (cache.contains(iface)) return cache.value(iface);
  qint64 mbps = -1;
#ifdef Q_OS_MACOS
  QProcess p;
  p.start(QStringLiteral("/sbin/ifconfig"), {iface});
  if (p.waitForFinished(1500)) mbps = parseIfconfigMediaMbps(QString::fromLocal8Bit(p.readAllStandardOutput()));
#else
  QFile f(QStringLiteral("/sys/class/net/%1/speed").arg(iface));
  if (f.open(QIODevice::ReadOnly)) {
    const qint64 v = QString::fromLatin1(f.readAll()).trimmed().toLongLong();
    if (v > 0) mbps = v;
  }
#endif
  cache.insert(iface, mbps);
  return mbps;
}
#endif

}  // namespace

LinkSample sampleLink(const QString &host)
{
  LinkSample s;
  const bool wantLoopback = isLocalHost(host);
  in_addr target {};
  if (!wantLoopback && ::inet_pton(AF_INET, host.trimmed().toLatin1().constData(), &target) != 1) return s;
#ifdef Q_OS_WIN
  // The interface table carries the counters, MTU and link speed; GetBestInterface picks the route.
  DWORD best = 0;
  if (!wantLoopback && GetBestInterface(target.s_addr, &best) != NO_ERROR) return s;
  PMIB_IF_TABLE2 table = nullptr;
  if (GetIfTable2(&table) != NO_ERROR) return s;
  for (ULONG i = 0; i < table->NumEntries; ++i) {
    const MIB_IF_ROW2 &row = table->Table[i];
    const bool loop = row.Type == IF_TYPE_SOFTWARE_LOOPBACK;
    if (wantLoopback ? !loop : row.InterfaceIndex != best) continue;
    s.iface = QString::fromWCharArray(row.Alias);
    s.loopback = loop;
    s.mtu = int(row.Mtu);
    s.speedMbps = loop || row.ReceiveLinkSpeed == 0 ? -1 : qint64(row.ReceiveLinkSpeed / 1000000ULL);
    s.rxBytes = row.InOctets;
    s.txBytes = row.OutOctets;
    s.valid = true;
    break;
  }
  FreeMibTable(table);
#else
  struct ifaddrs *list = nullptr;
  if (::getifaddrs(&list) != 0) return s;
  for (struct ifaddrs *a = list; a; a = a->ifa_next) {
    if (!a->ifa_addr || a->ifa_addr->sa_family != AF_INET || !(a->ifa_flags & IFF_UP)) continue;
    const bool loop = (a->ifa_flags & IFF_LOOPBACK) != 0;
    bool match = wantLoopback ? loop : false;
    if (!wantLoopback && a->ifa_netmask) {
      const auto addr = reinterpret_cast<const sockaddr_in *>(a->ifa_addr)->sin_addr.s_addr;
      const auto mask = reinterpret_cast<const sockaddr_in *>(a->ifa_netmask)->sin_addr.s_addr;
      match = !loop && (addr & mask) == (target.s_addr & mask);
    }
    if (match) { s.iface = QString::fromLatin1(a->ifa_name); s.loopback = loop; break; }
  }
  if (!s.iface.isEmpty()) {
#ifdef Q_OS_MACOS
    for (struct ifaddrs *a = list; a; a = a->ifa_next) {
      if (a->ifa_addr && a->ifa_addr->sa_family == AF_LINK && a->ifa_data
          && s.iface == QLatin1String(a->ifa_name)) {
        const auto *d = static_cast<const struct if_data *>(a->ifa_data);
        s.rxBytes = d->ifi_ibytes;
        s.txBytes = d->ifi_obytes;
        s.valid = true;
        break;
      }
    }
#else
    QFile dev(QStringLiteral("/proc/net/dev"));
    if (dev.open(QIODevice::ReadOnly)) {
      for (const QString &line : QString::fromLatin1(dev.readAll()).split('\n')) {
        const qsizetype colon = line.indexOf(':');
        if (colon < 0 || line.left(colon).trimmed() != s.iface) continue;
        const QStringList f = line.mid(colon + 1).split(QRegularExpression(QStringLiteral("\\s+")), Qt::SkipEmptyParts);
        if (f.size() >= 9) { s.rxBytes = f[0].toULongLong(); s.txBytes = f[8].toULongLong(); s.valid = true; }
        break;
      }
    }
#endif
  }
  ::freeifaddrs(list);
  if (s.valid) {
    s.mtu = interfaceMtu(s.iface.toLatin1());
    s.speedMbps = s.loopback ? -1 : interfaceSpeedMbps(s.iface);
  }
#endif
  return s;
}

QList<PsRow> ProcessTable::sample()
{
  const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
  const double wallSec = m_prevMs > 0 ? double(nowMs - m_prevMs) / 1000.0 : 0;
  const double memTotalBytes = machineMemGb() * 1073741824.0;
  const QHash<qint64, ProcInfo> all = readAllProcesses();
  QList<PsRow> rows;
  rows.reserve(all.size());
  QHash<qint64, double> nextCpu;
  for (auto it = all.constBegin(); it != all.constEnd(); ++it) {
    PsRow r;
    r.pid = it.key();
    r.ppid = it.value().ppid;
    r.name = it.value().name;
    r.rssKib = qint64(it.value().memBytes / 1024.0);
    r.memPct = memTotalBytes > 0 ? 100.0 * it.value().memBytes / memTotalBytes : 0;
    const auto prev = m_prevCpuSec.constFind(r.pid);
    if (wallSec > 0.2 && prev != m_prevCpuSec.constEnd())
      r.cpuPct = std::max(0.0, 100.0 * (it.value().cpuSec - prev.value()) / wallSec);
    nextCpu.insert(r.pid, it.value().cpuSec);
    rows.append(r);
  }
  m_prevCpuSec = nextCpu;
  m_prevMs = nowMs;
  return rows;
}

QList<QPair<PsRow, int>> processTreeBelow(qint64 root, const QList<PsRow> &rows)
{
  QHash<qint64, QList<int>> kids;
  for (int i = 0; i < rows.size(); ++i)
    if (rows[i].pid != rows[i].ppid) kids[rows[i].ppid].append(i);
  QList<QPair<PsRow, int>> out;
  QSet<qint64> seen{root};
  std::function<void(qint64, int)> walk = [&](qint64 pid, int depth) {
    for (int i : kids.value(pid)) {
      if (seen.contains(rows[i].pid)) continue;
      seen.insert(rows[i].pid);
      out.append({rows[i], depth});
      walk(rows[i].pid, depth + 1);
    }
  };
  walk(root, 1);
  return out;
}


QList<ThreadRow> ThreadTable::sample(qint64 pid)
{
  struct Raw { qint64 tid; QString name; double cpuSec; };
  QList<Raw> raw;
#if defined(Q_OS_MACOS)
  QVector<uint64_t> handles(4096);
  const int bytes = proc_pidinfo(int(pid), PROC_PIDLISTTHREADS, 0, handles.data(), int(size_t(handles.size()) * sizeof(uint64_t)));
  for (int i = 0; i < bytes / int(sizeof(uint64_t)); ++i) {
    struct proc_threadinfo ti {};
    if (proc_pidinfo(int(pid), PROC_PIDTHREADINFO, handles[i], &ti, sizeof(ti)) != int(sizeof(ti))) continue;
    raw.append({qint64(handles[i]), QString::fromUtf8(ti.pth_name), double(ti.pth_user_time + ti.pth_system_time) / 1e9});
  }
#elif defined(Q_OS_WIN)
  using GetThreadDescriptionFn = HRESULT(WINAPI *)(HANDLE, PWSTR *);
  static const auto getDescription = reinterpret_cast<GetThreadDescriptionFn>(
      reinterpret_cast<void *>(GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "GetThreadDescription")));
  HANDLE snap = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  if (snap != INVALID_HANDLE_VALUE) {
    THREADENTRY32 te {};
    te.dwSize = sizeof(te);
    for (BOOL more = Thread32First(snap, &te); more; more = Thread32Next(snap, &te)) {
      if (qint64(te.th32OwnerProcessID) != pid) continue;
      Raw r {qint64(te.th32ThreadID), QString(), 0.0};
      if (HANDLE h = OpenThread(THREAD_QUERY_LIMITED_INFORMATION, FALSE, te.th32ThreadID)) {
        FILETIME created, exited, kernel, user;
        if (GetThreadTimes(h, &created, &exited, &kernel, &user)) {
          const auto toSec = [](const FILETIME &f) {
            return double((quint64(f.dwHighDateTime) << 32) | f.dwLowDateTime) / 1e7;
          };
          r.cpuSec = toSec(kernel) + toSec(user);
        }
        PWSTR desc = nullptr;
        if (getDescription && SUCCEEDED(getDescription(h, &desc)) && desc) {
          r.name = QString::fromWCharArray(desc);
          LocalFree(desc);
        }
        CloseHandle(h);
      }
      raw.append(r);
    }
    CloseHandle(snap);
  }
#else
  static const double hz = double(sysconf(_SC_CLK_TCK));
  const QString base = QStringLiteral("/proc/%1/task").arg(pid);
  for (const QString &t : QDir(base).entryList(QDir::Dirs | QDir::NoDotAndDotDot)) {
    bool ok = false;
    const qint64 tid = t.toLongLong(&ok);
    if (!ok) continue;
    Raw r {tid, QString(), 0.0};
    QFile cf(base + "/" + t + "/comm");
    if (cf.open(QIODevice::ReadOnly)) r.name = QString::fromLocal8Bit(cf.readAll()).trimmed();
    QFile sf(base + "/" + t + "/stat");
    qint64 ppid = 0;
    double ticks = 0;
    if (sf.open(QIODevice::ReadOnly) && parseProcStat(QString::fromLocal8Bit(sf.readAll()), ppid, ticks))
      r.cpuSec = ticks / hz;
    raw.append(r);
  }
#endif
  const qint64 nowMs = QDateTime::currentMSecsSinceEpoch();
  const qint64 prevMs = m_prevMs.value(pid, 0);
  const double wallSec = prevMs > 0 ? double(nowMs - prevMs) / 1000.0 : 0;
  QList<ThreadRow> rows;
  rows.reserve(raw.size());
  for (const Raw &r : raw) {
    ThreadRow row;
    row.tid = r.tid;
    row.name = r.name;
    const auto prev = m_prevCpuSec.constFind(r.tid);
    if (wallSec > 0.2 && prev != m_prevCpuSec.constEnd())
      row.cpuPct = std::max(0.0, 100.0 * (r.cpuSec - prev.value()) / wallSec);
    m_prevCpuSec.insert(r.tid, r.cpuSec);
    rows.append(row);
  }
  m_prevMs.insert(pid, nowMs);
  std::sort(rows.begin(), rows.end(), [](const ThreadRow &a, const ThreadRow &b) { return a.cpuPct > b.cpuPct; });
  return rows;
}
QHash<qint64, NetPair> parseNettopBytes(const QString &text)
{
  QHash<qint64, NetPair> bytes;
  for (const QString &line : text.split('\n', Qt::SkipEmptyParts)) {
    const QStringList f = line.split(',');
    if (f.size() < 3) continue;
    const qsizetype dot = f[0].lastIndexOf('.');
    bool ok = false;
    const qint64 pid = dot > 0 ? f[0].mid(dot + 1).toLongLong(&ok) : 0;
    if (!ok) continue;
    NetPair &b = bytes[pid];
    b.in += f[1].toDouble();
    b.out += f[2].toDouble();
  }
  return bytes;
}

ProcessNetSampler::ProcessNetSampler() = default;

ProcessNetSampler::~ProcessNetSampler()
{
  if (m_run) {
    m_run->kill();
    m_run->waitForFinished(500);
    delete m_run;
  }
}

QHash<qint64, NetPair> ProcessNetSampler::sampleMbps()
{
#ifdef Q_OS_MACOS
  const qint64 now = QDateTime::currentMSecsSinceEpoch();
  if (m_run) {
    if (m_run->state() != QProcess::NotRunning) {
      if (now - m_runStartedMs > 10000) { m_run->kill(); m_run->waitForFinished(200); delete m_run; m_run = nullptr; }
      return m_last;                                   // still sampling: answer with the last rates
    }
    const QHash<qint64, NetPair> bytes = parseNettopBytes(QString::fromLocal8Bit(m_run->readAllStandardOutput()));
    delete m_run;
    m_run = nullptr;
    if (!bytes.isEmpty()) {
      if (m_prevMs) {
        const double dt = double(m_runStartedMs - m_prevMs) / 1000.0;
        m_last.clear();
        for (auto it = bytes.constBegin(); dt > 0 && it != bytes.constEnd(); ++it) {
          const NetPair before = m_prevBytes.value(it.key(), it.value());
          if (it.value().in >= before.in && it.value().out >= before.out)
            m_last.insert(it.key(), {(it.value().in - before.in) * 8.0 / dt / 1e6,
                                     (it.value().out - before.out) * 8.0 / dt / 1e6});
        }
      }
      m_prevBytes = bytes;
      m_prevMs = m_runStartedMs;
    }
  }
  if (!m_run && now - m_runStartedMs >= 2000) {
    m_run = new QProcess();
    m_run->start(QStringLiteral("/usr/bin/nettop"), {"-P", "-L", "1", "-J", "bytes_in,bytes_out", "-x"});
    m_runStartedMs = now;
  }
#endif
  return m_last;
}
}  // namespace carla_studio_stats
