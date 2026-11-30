// Copyright (C) 2026 Abdul, Hashim.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// carla-studio-cli_camera - stream every camera preset from a running simulator and report
// the bandwidth the sensor preview would show.
//
// Usage:
//   carla-studio camera-test --list
//   carla-studio camera-test [--host <ip>] [--port <rpc-port>] [--seconds <n>]
//                            [--preset <id>]... [--vendor <sensor maker>] [--map <town>] [--modes first|all]
//                            [--json <file>] [--save-dir <dir>]
//
// For each preset the camera is spawned with the attributes Studio's sensor panel applies
// (toCarlaAttrs: resolution, FOV, sensor_tick from the chosen fps mode), frames are counted
// for --seconds after a short warm-up, and the preview's bandwidth rule is used:
//   Mbps = bytes * 8 / (elapsed_ms * 1000), bytes = width * height * sizeof(Color).

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QString>
#include <QStringList>
#include <QTextStream>

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>
#include <atomic>
#include <chrono>
#include <thread>

#include "sensors/camera_presets.h"

#ifdef CARLA_STUDIO_WITH_LIBCARLA
#include <carla/client/ActorBlueprint.h>
#include <carla/client/BlueprintLibrary.h>
#include <carla/client/Client.h>
#include <carla/client/Map.h>
#include <carla/client/Sensor.h>
#include <carla/client/World.h>
#include <carla/geom/Transform.h>
#include <carla/sensor/data/Image.h>
#endif

namespace {

QTextStream &out() { static QTextStream s(stdout); return s; }
QTextStream &err() { static QTextStream s(stderr); return s; }

void log(const QString &l)    { out() << "[camera-test] " << l << "\n"; out().flush(); }
void logErr(const QString &l) { err() << "[camera-test] ERROR: " << l << "\n"; err().flush(); }

struct Result {
  QString id;
  QString maker;
  QString mode;
  int reqW = 0, reqH = 0;
  double reqFps = 0.0;
  int gotW = 0, gotH = 0;
  qint64 frames = 0;
  double fps = 0.0;
  double mbPerSec = 0.0;
  double mbps = 0.0;
  double reqMbps = 0.0;
  double wireMbps = -1.0;       // real bytes seen on the loopback interface (lo0 / lo), -1 = unavailable
  double lumaMean = 0.0;        // content check on one measured frame
  double lumaStd = 0.0;
  QString png;
  double firstFrameMs = -1.0;
  bool pass = false;
  QString note;
};

// Network interface that carries traffic to `host`: loopback for localhost, otherwise whatever the
// routing table picks (e.g. the Thunderbolt bridge). Empty when it cannot be determined.
[[maybe_unused]] QString wireInterfaceFor(const QString &host) {
#if defined(Q_OS_MACOS)
  if (host == QLatin1String("127.0.0.1") || host == QLatin1String("localhost")) return QStringLiteral("lo0");
  QProcess p;
  p.start(QStringLiteral("/sbin/route"), {QStringLiteral("-n"), QStringLiteral("get"), host});
  if (!p.waitForFinished(3000)) return {};
  for (const QString &line : QString::fromLocal8Bit(p.readAllStandardOutput()).split('\n')) {
    const QString t = line.trimmed();
    if (t.startsWith(QLatin1String("interface:"))) return t.mid(10).trimmed();
  }
  return {};
#else
  if (host == QLatin1String("127.0.0.1") || host == QLatin1String("localhost")) return QStringLiteral("lo");
  QProcess p;
  p.start(QStringLiteral("ip"), {QStringLiteral("route"), QStringLiteral("get"), host});
  if (!p.waitForFinished(3000)) return {};
  const QStringList t = QString::fromLocal8Bit(p.readAllStandardOutput()).simplified().split(' ');
  const qsizetype i = t.indexOf(QStringLiteral("dev"));
  return (i >= 0 && i + 1 < t.size()) ? t[i + 1] : QString();
#endif
}

// Cumulative bytes received on `iface`: the real traffic on the wire, as opposed to the payload
// size of the decoded frames. -1 when it cannot be read on this platform.
[[maybe_unused]] qint64 interfaceBytes(const QString &iface) {
#if defined(Q_OS_MACOS)
  if (iface.isEmpty()) return -1;
  QProcess p;
  p.start(QStringLiteral("/usr/sbin/netstat"), {QStringLiteral("-ib"), QStringLiteral("-I"), iface});
  if (!p.waitForFinished(3000)) return -1;
  const QStringList lines = QString::fromLocal8Bit(p.readAllStandardOutput()).split('\n');
  for (const QString &line : lines) {
    if (!line.contains(QStringLiteral("<Link#"))) continue;
    const QStringList t = line.simplified().split(' ');
    QList<qint64> nums;                       // ipkts ierrs ibytes opkts oerrs obytes coll
    for (int i = static_cast<int>(t.size()) - 1; i >= 0 && nums.size() < 7; --i) {
      bool ok = false;
      const qint64 v = t[i].toLongLong(&ok);
      if (!ok) break;
      nums.prepend(v);
    }
    if (nums.size() == 7) return nums[2];
  }
  return -1;
#else
  QFile f(QStringLiteral("/proc/net/dev"));
  if (!f.open(QIODevice::ReadOnly)) return -1;
  for (const QByteArray &raw : f.readAll().split('\n')) {
    const QString line = QString::fromLocal8Bit(raw).trimmed();
    if (!line.startsWith(iface + QLatin1Char(':'))) continue;
    const QStringList t = line.mid(iface.size() + 1).simplified().split(' ');
    if (!t.isEmpty()) return t[0].toLongLong();
  }
  return -1;
#endif
}

QList<studio::sensors::CameraPreset> loadCatalog() {
  QFile f(QStringLiteral(":/sensors/camera_presets.json"));
  if (!f.open(QIODevice::ReadOnly)) return {};
  QString error;
  const auto list = studio::sensors::parseCatalog(f.readAll(), &error);
  if (!error.isEmpty()) logErr("catalog: " + error);
  return list;
}

#ifdef CARLA_STUDIO_WITH_LIBCARLA
namespace cc  = carla::client;
namespace csd = carla::sensor::data;

Result runOne(cc::World &world, const carla::geom::Transform &where,
              const studio::sensors::CameraPreset &p, int fpsIndex, double seconds,
              const QString &saveDir, const QString &wireIface) {
  using clock = std::chrono::steady_clock;
  Result r;
  r.id = p.id;
  r.maker = p.sensorMaker;
  const auto attrs = studio::sensors::toCarlaAttrs(p, 0, fpsIndex);
  r.reqW = attrs.imageSizeX;
  r.reqH = attrs.imageSizeY;
  r.reqFps = (fpsIndex >= 0 && fpsIndex < p.fpsModes.size()) ? p.fpsModes[fpsIndex].fps : 0.0;
  r.mode = QString("%1x%2@%3").arg(r.reqW).arg(r.reqH).arg(r.reqFps);
  r.reqMbps = static_cast<double>(r.reqW) * r.reqH * 4.0 * 8.0 * r.reqFps / 1e6;

  try {
    auto lib = world.GetBlueprintLibrary()->Filter(attrs.blueprintId.toStdString());
    if (lib->size() == 0) { r.note = "blueprint " + attrs.blueprintId + " not in this simulator"; return r; }
    cc::ActorBlueprint bp = *lib->begin();
    auto setAttr = [&](const char *name, const QString &value) {
      if (bp.ContainsAttribute(name)) bp.SetAttribute(name, value.toStdString());
    };
    setAttr("image_size_x", QString::number(attrs.imageSizeX));
    setAttr("image_size_y", QString::number(attrs.imageSizeY));
    if (!attrs.blueprintId.endsWith("fisheye")) setAttr("fov", QString::number(attrs.fov));
    setAttr("sensor_tick", QString::number(attrs.sensorTick, 'f', 6));

    auto actor = world.SpawnActor(bp, where);
    auto sensor = std::static_pointer_cast<cc::Sensor>(actor);

    std::atomic<qint64> frames{0}, bytes{0};
    std::atomic<int> w{0}, h{0};
    std::atomic<qint64> firstMs{-1};
    std::atomic<bool> wantShot{false};
    std::mutex shotMutex;
    QImage shot;
    const auto t0 = clock::now();
    sensor->Listen([&](carla::SharedPtr<carla::sensor::SensorData> data) {
      auto image = std::static_pointer_cast<csd::Image>(data);
      if (!image) return;
      if (firstMs.load() < 0)
        firstMs = std::chrono::duration_cast<std::chrono::milliseconds>(clock::now() - t0).count();
      w = static_cast<int>(image->GetWidth());
      h = static_cast<int>(image->GetHeight());
      bytes += static_cast<qint64>(image->size()) * static_cast<qint64>(sizeof(csd::Color));
      ++frames;
      if (wantShot.exchange(false) && w.load() > 0 && h.load() > 0) {
        // Copy one measured frame (BGRA) for the content check and the saved PNG.
        QImage img(w.load(), h.load(), QImage::Format_RGB32);
        const uchar *src = reinterpret_cast<const uchar *>(&(*image)[0]);
        const size_t rowBytes = static_cast<size_t>(w.load()) * 4u;
        for (int y = 0; y < h.load(); ++y)
          std::memcpy(img.scanLine(y), src + static_cast<size_t>(y) * rowBytes, rowBytes);
        std::lock_guard<std::mutex> lock(shotMutex);
        shot = std::move(img);
      }
    });

    // Warm-up (shader/texture creation on the first frames), then the measured window.
    std::this_thread::sleep_for(std::chrono::seconds(3));
    const qint64 f0 = frames.load(), b0 = bytes.load();
    const qint64 lo0 = interfaceBytes(wireIface);
    const auto m0 = clock::now();
    wantShot = true;
    std::this_thread::sleep_for(std::chrono::milliseconds(static_cast<long long>(seconds * 1000.0)));
    const qint64 f1 = frames.load(), b1 = bytes.load();
    const qint64 lo1 = interfaceBytes(wireIface);
    const double elapsedMs = static_cast<double>(
        std::chrono::duration_cast<std::chrono::milliseconds>(clock::now() - m0).count());

    sensor->Stop();
    sensor->Destroy();

    r.gotW = w.load();
    r.gotH = h.load();
    r.frames = f1 - f0;
    r.firstFrameMs = static_cast<double>(firstMs.load());
    if (elapsedMs > 0.0) {
      r.fps = static_cast<double>(r.frames) * 1000.0 / elapsedMs;
      r.mbps = static_cast<double>(b1 - b0) * 8.0 / (elapsedMs * 1000.0);   // preview's rule
      r.mbPerSec = r.mbps / 8.0;
      if (lo0 >= 0 && lo1 >= lo0)
        r.wireMbps = static_cast<double>(lo1 - lo0) * 8.0 / (elapsedMs * 1000.0);
    }
    {
      std::lock_guard<std::mutex> lock(shotMutex);
      if (!shot.isNull()) {
        double sum = 0.0, sum2 = 0.0;
        qint64 n = 0;
        for (int y = 0; y < shot.height(); y += 7) {
          const QRgb *row = reinterpret_cast<const QRgb *>(shot.constScanLine(y));
          for (int x = 0; x < shot.width(); x += 11) {
            const double l = 0.299 * qRed(row[x]) + 0.587 * qGreen(row[x]) + 0.114 * qBlue(row[x]);
            sum += l; sum2 += l * l; ++n;
          }
        }
        if (n > 0) {
          r.lumaMean = sum / static_cast<double>(n);
          r.lumaStd = std::sqrt(std::max(0.0, sum2 / static_cast<double>(n) - r.lumaMean * r.lumaMean));
        }
        if (!saveDir.isEmpty()) {
          QDir().mkpath(saveDir);
          const QImage small = shot.width() > 1280 ? shot.scaledToWidth(1280, Qt::SmoothTransformation) : shot;
          r.png = QDir(saveDir).filePath(QString("%1_%2x%3.png").arg(p.id).arg(r.gotW).arg(r.gotH));
          small.save(r.png);
        }
      }
    }
    // PASS = frames arrived at the requested size AND the image is not blank/uniform.
    r.pass = r.frames > 0 && r.gotW == r.reqW && r.gotH == r.reqH && r.lumaStd > 1.0;
    if (r.frames == 0) r.note = "no frames received";
    else if (r.lumaStd <= 1.0) r.note = "blank/uniform image";
    else if (r.gotW != r.reqW || r.gotH != r.reqH)
      r.note = QString("size mismatch: got %1x%2").arg(r.gotW).arg(r.gotH);
    else if (r.reqFps > 0.0 && r.fps < 0.9 * r.reqFps) r.note = "sim-limited fps";
  } catch (const std::exception &e) {
    r.note = QString("exception: ") + e.what();
  }
  return r;
}
#endif

}  // namespace

int carla_cli_camera_test_main(int argc, char **argv) {
  QCoreApplication app(argc, argv);
  const QStringList args = app.arguments();

  QString host = QStringLiteral("127.0.0.1");
  QString mapName;   // --map: load this town first (a lighter map fits small GPUs)
  int port = 2000;
  double seconds = 6.0;
  QStringList only;
  QString vendor, jsonPath, saveDir, modes = QStringLiteral("first");
  bool list = false;
  for (int i = 1; i < args.size(); ++i) {
    const QString a = args[i];
    const bool more = i + 1 < args.size();
    if (a == "--list") list = true;
    else if (a == "--host" && more) host = args[++i];
    else if (a == "--map" && more) mapName = args[++i];
    else if (a == "--port" && more) port = args[++i].toInt();
    else if (a == "--seconds" && more) seconds = args[++i].toDouble();
    else if (a == "--preset" && more) only << args[++i];
    else if (a == "--vendor" && more) vendor = args[++i];
    else if (a == "--modes" && more) modes = args[++i];
    else if (a == "--json" && more) jsonPath = args[++i];
    else if (a == "--save-dir" && more) saveDir = args[++i];
  }

  QList<studio::sensors::CameraPreset> presets = loadCatalog();
  if (presets.isEmpty()) { logErr("camera preset catalog is empty or unreadable"); return 2; }
  presets.erase(std::remove_if(presets.begin(), presets.end(), [&](const auto &p) {
    if (!only.isEmpty() && !only.contains(p.id)) return true;
    if (!vendor.isEmpty() && !p.sensorMaker.contains(vendor, Qt::CaseInsensitive)) return true;
    return false;
  }), presets.end());

  if (list) {
    for (const auto &p : presets) {
      log(QString("%1 | %2 %3 | %4x%5 | %6 | modes: %7")
              .arg(p.id, p.sensorMaker, p.sensorPart).arg(p.activeWidth).arg(p.activeHeight)
              .arg(p.interface).arg(p.fpsModes.size()));
    }
    log(QString("%1 presets").arg(presets.size()));
    return 0;
  }
  if (presets.isEmpty()) { logErr("no preset matches the filter"); return 2; }

#ifndef CARLA_STUDIO_WITH_LIBCARLA
  Q_UNUSED(host);
  Q_UNUSED(port);
  Q_UNUSED(seconds);
  Q_UNUSED(modes);
  Q_UNUSED(jsonPath);
  logErr("this Studio was built without libCARLA; rebuild with CARLA_DIR set");
  return 2;
#else
  QList<Result> results;
  try {
    cc::Client client(host.toStdString(), static_cast<uint16_t>(port));
    client.SetTimeout(std::chrono::seconds(30));
    log(QString("server %1, client %2, %3:%4")
            .arg(QString::fromStdString(client.GetServerVersion()),
                 QString::fromStdString(client.GetClientVersion()), host).arg(port));
    if (!mapName.isEmpty()) {
      log(QString("loading map %1 ...").arg(mapName));
      client.SetTimeout(std::chrono::seconds(120));
      client.LoadWorld(mapName.toStdString());
      client.SetTimeout(std::chrono::seconds(10));
    }
    auto world = client.GetWorld();
    const auto spawns = world.GetMap()->GetRecommendedSpawnPoints();
    if (spawns.empty()) { logErr("map has no spawn points"); return 2; }
    const QString wireIface = wireInterfaceFor(host);
    log(QString("wire bytes are read from interface %1 (route to %2)")
            .arg(wireIface.isEmpty() ? QStringLiteral("(unknown)") : wireIface, host));
    carla::geom::Transform where = spawns.front();
    where.location.z += 2.5f;
    log(QString("map %1; %2 preset(s), %3 s measured per camera after 3 s warm-up")
            .arg(QString::fromStdString(world.GetMap()->GetName())).arg(presets.size()).arg(seconds));

    for (const auto &p : presets) {
      const int nModes = static_cast<int>(p.fpsModes.size());
      const int last = (modes == "all") ? nModes : 1;
      for (int m = 0; m < std::max(1, last); ++m) {
        Result r = runOne(world, where, p, m, seconds, saveDir, wireIface);
        log(QString("%1 [%2] %3 -> %4 fps (req %5) | preview payload %6 Mbps | wire %7 Mbps | "
                    "image mean=%8 sd=%9 | frames=%10  %11%12")
                .arg(r.id, r.maker, r.mode)
                .arg(r.fps, 0, 'f', 1).arg(r.reqFps, 0, 'f', 0)
                .arg(r.mbps, 0, 'f', 1)
                .arg(r.wireMbps >= 0 ? QString::number(r.wireMbps, 'f', 1) : QStringLiteral("n/a"))
                .arg(r.lumaMean, 0, 'f', 1).arg(r.lumaStd, 0, 'f', 1)
                .arg(r.frames)
                .arg(r.pass ? "PASS" : "FAIL", r.note.isEmpty() ? QString() : " (" + r.note + ")"));
        results << r;
      }
    }
  } catch (const std::exception &e) {
    logErr(QString("simulator connection failed: ") + e.what());
    return 2;
  }

  int pass = 0;
  QJsonArray arr;
  for (const auto &r : results) {
    if (r.pass) ++pass;
    arr.append(QJsonObject{{"id", r.id}, {"maker", r.maker}, {"mode", r.mode}, {"pass", r.pass},
                           {"fps", r.fps}, {"mbps", r.mbps}, {"mb_per_s", r.mbPerSec},
                           {"requested_mbps", r.reqMbps}, {"wire_mbps_lo0", r.wireMbps},
                           {"luma_mean", r.lumaMean}, {"luma_std", r.lumaStd}, {"png", r.png}, {"frames", static_cast<double>(r.frames)},
                           {"note", r.note}});
  }
  QStringList makers;
  for (const auto &r : results) if (!makers.contains(r.maker)) makers << r.maker;
  log(QString("SUMMARY: %1 of %2 camera runs PASS; vendors covered: %3")
          .arg(pass).arg(results.size()).arg(makers.join(", ")));
  if (!jsonPath.isEmpty()) {
    QFile f(jsonPath);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
      f.write(QJsonDocument(arr).toJson());
  }
  return pass == results.size() ? 0 : 1;
#endif
}
