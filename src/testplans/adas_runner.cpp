// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "testplans/adas_runner.h"

#include <QDir>
#include <QFile>
#include <QImage>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QSettings>
#include <QStandardPaths>
#include <QTextStream>

#include "testplans/test_plans.h"

#ifdef CARLA_STUDIO_WITH_LIBCARLA
#include <carla/client/Actor.h>
#include <carla/client/ActorBlueprint.h>
#include <carla/client/BlueprintLibrary.h>
#include <carla/client/Client.h>
#include <carla/client/Map.h>
#include <carla/client/Sensor.h>
#include <carla/client/Vehicle.h>
#include <carla/client/Waypoint.h>
#include <carla/client/Walker.h>
#include <carla/client/World.h>
#include <carla/geom/BoundingBox.h>
#include <carla/geom/Transform.h>
#include <carla/road/Lane.h>
#include <carla/rpc/VehicleControl.h>
#include <carla/rpc/VehicleLightState.h>
#include <carla/rpc/WeatherParameters.h>
#include <carla/rpc/WalkerControl.h>
#include <carla/sensor/data/CollisionEvent.h>
#include <carla/sensor/data/Image.h>
#if __has_include(<carla/agents/navigation/BehaviorAgent.h>)
#include <carla/agents/navigation/BehaviorAgent.h>
#define STUDIO_ADAS_HAS_NAV_AGENTS 1
#endif

#include <atomic>
#include <cstring>
#include <chrono>
#include <cmath>
#include <memory>
#include <optional>
#include <thread>
#include <vector>
#endif

namespace studio::testplans::adas {


QString defaultVideoDir()
{
  QString movies = QStandardPaths::writableLocation(QStandardPaths::MoviesLocation);
  if (movies.isEmpty()) movies = QDir::homePath() + "/Movies";
  return movies + "/CARLA Studio/ADAS demos";
}

namespace {

QString slug(QString s)
{
  s = s.toLower();
  QString out;
  for (const QChar c : s) out += c.isLetterOrNumber() ? c : QChar('-');
  while (out.contains("--")) out.replace("--", "-");
  while (out.startsWith('-')) out.remove(0, 1);
  while (out.endsWith('-')) out.chop(1);
  return out;
}

// Folder that groups a scenario with its relatives, numbered so a file browser lists them in a sensible order.
[[maybe_unused]] QString categoryFolder(const Scenario &sc)
{
  if (sc.id.startsWith("ccr-") || sc.id == "ftap") return "1-car-to-car";
  if (sc.id.startsWith("ped-")) return "2-pedestrian";
  if (sc.id.startsWith("cyc-")) return "3-cyclist";
  if (sc.id.startsWith("ptw-")) return "4-two-wheeler";
  if (sc.id == "lane-keep" || sc.id == "speed-limit") return "5-lane-and-speed";
  return "6-cut-in-cut-out-blind-spot";
}

// "<id>_<what it shows>_<who drives>_<map>_<result>", for example
// ccr-stationary_car-to-car-rear-stationary-target-ccrs_l5-driver_town01_fail
[[maybe_unused]] QString videoBase(const Scenario &sc, bool manual, const QString &map, bool pass)
{
  return QString("%1_%2_%3_%4_%5").arg(sc.id, slug(sc.title), manual ? "my-controller" : "l5-driver",
                                       slug(map.isEmpty() ? "map" : map), pass ? "pass" : "fail");
}

}  // namespace

QString videoFolderFor(const QString &regionId, const QString &protocolName)
{
  return regionId + "/" + slug(protocolName);
}

QString videoNameFor(const Scenario &scenario, const QString &variantLabel)
{
  return scenario.id + "_" + (variantLabel.isEmpty() || variantLabel == "default" ? slug(scenario.title) : variantLabel);
}

void writeVideoIndex(const QString &dir)
{
  QFile f(dir + "/index.md");
  if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) return;
  QTextStream o(&f);
  o << "# ADAS demos\n\nVideos recorded by Studio, kept on this computer, one folder per standard and protocol. "
       "A file name reads: scenario, the standard's variant, who drove (`l5-driver` or `my-controller`), the map and "
       "the result. Each video has a `.json` with the numbers and which values were used. "
       "Values marked *published* come from the standard's text; the others are Studio's representative values.\n\n";
  for (const auto &region : studio::testplans::regions()) {
    QString block;
    for (const auto &p : region.protocols) {
      if (!demoFor(region.id, p.name).runnable()) continue;
      const QString folder = region.id + "/" + slug(p.name);
      const QStringList files = QDir(dir + "/" + folder).entryList({"*.mp4"}, QDir::Files, QDir::Name);
      if (files.isEmpty()) continue;
      block += QString("### %1\n\n").arg(p.name);
      for (const QString &name : files) block += QString("- [%1](%2/%1)\n").arg(name, folder);
      block += "\n";
    }
    if (!block.isEmpty()) o << "## " << region.label << "\n\n" << block;
  }
}

#ifndef CARLA_STUDIO_WITH_LIBCARLA

bool runnerAvailable() { return false; }
bool l5DriverAvailable() { return false; }

RunResult runScenario(const Scenario &, const RunOptions &)
{
  RunResult r;
  r.error = "This Studio was built without libCARLA. Build it with: make all CARLA_DIR=/path/to/carla";
  return r;
}

#else

namespace cc = carla::client;
namespace cg = carla::geom;

bool runnerAvailable() { return true; }
#ifdef STUDIO_ADAS_HAS_NAV_AGENTS
bool l5DriverAvailable() { return true; }
#else
bool l5DriverAvailable() { return false; }
#endif

namespace {

constexpr double kKph = 1.0 / 3.6;

double norm(const cg::Vector3D &v) { return std::sqrt(double(v.x) * v.x + double(v.y) * v.y + double(v.z) * v.z); }
double dot2(const cg::Vector3D &a, const cg::Vector3D &b) { return double(a.x) * b.x + double(a.y) * b.y; }
double dist2(const cg::Location &a, const cg::Location &b) { return std::hypot(double(a.x) - b.x, double(a.y) - b.y); }

cg::Vector3D scaled(const cg::Vector3D &v, double k)
{
  return cg::Vector3D(static_cast<float>(v.x * k), static_cast<float>(v.y * k), static_cast<float>(v.z * k));
}
cg::Vector3D plus(const cg::Vector3D &a, const cg::Vector3D &b) { return cg::Vector3D(a.x + b.x, a.y + b.y, a.z + b.z); }

// The lane centre `ahead` metres after `start`, following the lane.
carla::SharedPtr<cc::Waypoint> waypointAhead(const carla::SharedPtr<cc::Waypoint> &start, double ahead)
{
  auto wp = start;
  double travelled = 0;
  while (travelled < ahead) {
    const double step = std::min(5.0, ahead - travelled);
    auto next = wp->GetNext(step);
    if (next.empty()) break;
    wp = next.front();
    travelled += step;
  }
  return wp;
}

// A stretch of one driving lane that stays straight for `lengthM`, searched over the whole map.
// `bestM` reports the longest straight found, for the message when there is none.
carla::SharedPtr<cc::Waypoint> findStraight(const carla::SharedPtr<cc::Map> &map, double lengthM, double &bestM)
{
  bestM = 0;
  carla::SharedPtr<cc::Waypoint> bestWp;
  for (const auto &start : map->GenerateWaypoints(25.0)) {
    if (!start || start->IsJunction() || start->GetType() != carla::road::Lane::LaneType::Driving) continue;
    // Start only where the lane begins a straight: the lane behind must not already be straight with it.
    const double yaw0 = start->GetTransform().rotation.yaw;
    auto wp = start;
    double travelled = 0;
    while (travelled < lengthM) {
      auto next = wp->GetNext(10.0);
      if (next.empty()) break;
      auto cand = next.front();
      double dy = std::fmod(std::fabs(double(cand->GetTransform().rotation.yaw) - yaw0), 360.0);
      if (dy > 180.0) dy = 360.0 - dy;
      if (cand->IsJunction() || dy > 5.0 || cand->GetLaneId() != start->GetLaneId()) break;
      wp = cand;
      travelled += 10.0;
    }
    if (travelled > bestM) { bestM = travelled; bestWp = start; }
    if (travelled >= lengthM) return start;
  }
  return nullptr;
}

// How far an actor's box reaches from its centre towards a point, taking its heading into account.
double reach(const cg::Transform &tf, const cg::Vector3D &extent, const cg::Location &toward)
{
  const double dx = double(toward.x) - tf.location.x, dy = double(toward.y) - tf.location.y;
  const double d = std::hypot(dx, dy);
  if (d < 1e-6) return 0.0;
  const auto f = tf.GetForwardVector(), r = tf.GetRightVector();
  const double along = std::fabs((dx * f.x + dy * f.y) / d), across = std::fabs((dx * r.x + dy * r.y) / d);
  return along * double(extent.x) + across * double(extent.y);
}

double angDiff(double a, double b)
{
  double d = std::fmod(a - b, 360.0);
  if (d > 180.0) d -= 360.0;
  if (d <= -180.0) d += 360.0;
  return d;
}

carla::SharedPtr<cc::Waypoint> waypointBack(const carla::SharedPtr<cc::Waypoint> &from, double dist)
{
  auto w = from;
  double t = 0;
  while (t < dist) {
    auto prev = w->GetPrevious(5.0);
    if (prev.empty()) break;
    w = prev.front();
    t += 5.0;
  }
  return w;
}

// A junction where the ego can turn left across the lane of an oncoming car that drives straight on (Euro NCAP
// FTAP: the car under test turns). CARLA's yaw grows clockwise, so a left turn lowers it by about 90 degrees.
struct FtapPlace {
  carla::SharedPtr<cc::Waypoint> egoStart, targetStart;
  cg::Location egoDest, targetDest, centre;
};

std::optional<FtapPlace> findFtap(const carla::SharedPtr<cc::Map> &map, double egoApproachM, double targetApproachM)
{
  for (const auto &junction : map->GetJunctions()) {
    const auto pairs = junction->GetWaypoints();
    for (const auto &ego : pairs) {
      const double yIn = ego.first->GetTransform().rotation.yaw, yOut = ego.second->GetTransform().rotation.yaw;
      if (std::fabs(angDiff(yOut, yIn - 90.0)) > 30.0) continue;                 // the ego turns left
      for (const auto &tgt : pairs) {
        const double tIn = tgt.first->GetTransform().rotation.yaw, tOut = tgt.second->GetTransform().rotation.yaw;
        if (std::fabs(angDiff(tIn, yIn + 180.0)) > 20.0) continue;               // coming the other way
        if (std::fabs(angDiff(tOut, tIn)) > 15.0) continue;                      // and going straight on
        auto egoStart = waypointBack(ego.first, egoApproachM);
        auto tgtStart = waypointBack(tgt.first, targetApproachM);
        if (egoStart->IsJunction() || tgtStart->IsJunction()) continue;
        FtapPlace p;
        p.egoStart = egoStart; p.targetStart = tgtStart;
        p.egoDest = waypointAhead(ego.second, 60.0)->GetTransform().location;
        p.targetDest = waypointAhead(tgt.second, 40.0)->GetTransform().location;
        p.centre = junction->GetBoundingBox().location;
        return p;
      }
    }
  }
  return std::nullopt;
}

const cc::ActorBlueprint *firstMatch(const carla::SharedPtr<cc::BlueprintLibrary> &lib, const std::vector<std::string> &ids)
{
  for (const auto &id : ids)
    if (const auto *bp = lib->Find(id)) return bp;
  return nullptr;
}

struct Target {
  ActorSpec spec;
  carla::SharedPtr<cc::Actor> actor;
  cg::Location lanePoint;          // lane centre at aheadM
  bool started = false;            // crossing or cut moves
  bool done = false;
  double startedAt = 0;
  double speed = 0;                // current speed (m/s) for vehicles that brake
  bool walker = false;
  double tReach = 0;               // JunctionLeftTurn: seconds the car needs to reach the junction centre
  cg::Location dest;               // JunctionLeftTurn: where it is headed
#ifdef STUDIO_ADAS_HAS_NAV_AGENTS
  std::shared_ptr<carla::agents::navigation::BehaviorAgent> agent;
#endif
};

}  // namespace

RunResult runScenario(const Scenario &sc, const RunOptions &opt)
{
  RunResult res;
  auto say = [&](const QString &line) { if (opt.log) opt.log(line); };
  auto cancelled = [&]() { return opt.cancelled && opt.cancelled(); };

  std::vector<carla::SharedPtr<cc::Actor>> spawned;   // everything to destroy at the end
  auto cleanup = [&]() {
    for (auto it = spawned.rbegin(); it != spawned.rend(); ++it) {
      try { if (*it) (*it)->Destroy(); } catch (...) {}
    }
    spawned.clear();
  };

  try {
    say(QString("Connecting to %1:%2 ...").arg(opt.host).arg(opt.port));
    cc::Client client(opt.host.toStdString(), static_cast<uint16_t>(opt.port));
    client.SetTimeout(std::chrono::seconds(15));
    // Map names differ between CARLA versions (Town04, Town04_Opt, a full /Game path): match by base name.
    std::string mapName = opt.map.toStdString();
    if (!mapName.empty()) {
      const std::string want = mapName;
      bool found = false;
      QStringList names;
      for (const std::string &m : client.GetAvailableMaps()) {
        const std::string base = m.substr(m.find_last_of('/') + 1);
        names << QString::fromStdString(base);
        if (m == want || base == want || base == want + "_Opt") { mapName = m; found = true; break; }
      }
      if (!found) { res.error = QString("Map '%1' is not in this simulator. Available: %2").arg(opt.map, names.join(", ")); return res; }
    }
    cc::World world = mapName.empty() ? client.GetWorld() : client.LoadWorldIfDifferent(mapName);
    auto map = world.GetMap();
    auto lib = world.GetBlueprintLibrary();
    say("Map: " + QString::fromStdString(map->GetName()));

    // --- where -------------------------------------------------------------------------------
    carla::SharedPtr<cc::Waypoint> startWp;
    std::optional<cg::Location> destination;
    std::optional<FtapPlace> ftap;
    if (sc.route) {
      const auto points = map->GetRecommendedSpawnPoints();
      for (const auto &sp : points) {
        auto w = map->GetWaypoint(sp.location);
        if (!w || w->IsJunction()) continue;
        const auto fwd = sp.GetForwardVector();
        double best = -1;
        for (const auto &c : points) {
          const double d = dist2(sp.location, c.location);
          if (d < 250 || d > 700) continue;
          const double dotF = (double(c.location.x - sp.location.x) * fwd.x + double(c.location.y - sp.location.y) * fwd.y) / d;
          if (dotF > 0.4 && dotF * d > best) { best = dotF * d; destination = c.location; }
        }
        if (destination) { startWp = w; break; }
      }
    } else if (sc.junction) {
      double targetApproach = 40.0;
      for (const auto &a : sc.actors) if (a.motion == Motion::JunctionOncoming) targetApproach = a.aheadM;
      ftap = findFtap(map, sc.straightM, targetApproach);
      if (!ftap) { res.error = "This map has no junction where the ego can turn left across an oncoming car."; return res; }
      startWp = ftap->egoStart;
      destination = ftap->egoDest;
    } else {
      double bestM = 0;
      startWp = findStraight(map, sc.straightM, bestM);
      if (!startWp) {
        res.error = QString("No lane on this map stays straight for %1 m (the longest is %2 m). Try --map Town04 (highway).")
                        .arg(sc.straightM, 0, 'f', 0).arg(bestM, 0, 'f', 0);
        return res;
      }
    }
    if (!startWp) { res.error = "No suitable road found on this map for the scenario."; return res; }
    const cg::Transform startTf = startWp->GetTransform();
    const cg::Vector3D fwd = startTf.GetForwardVector();
    const cg::Vector3D right = startTf.GetRightVector();
    if (!sc.route && !sc.junction) destination = waypointAhead(startWp, std::max(sc.straightM - 20.0, 50.0))->GetTransform().location;

    // --- ego ---------------------------------------------------------------------------------
    std::vector<std::string> egoIds;
    const QString cfg = !opt.vehicle.isEmpty() ? opt.vehicle
        : QSettings().value("vehicle/blueprint", "vehicle.lincoln.mkz_2017").toString().trimmed();
    egoIds.push_back(cfg.toStdString());
    for (const char *alt : {"vehicle.lincoln.mkz_2017", "vehicle.lincoln.mkz", "vehicle.lincoln.mkz_2020"}) egoIds.push_back(alt);
    const cc::ActorBlueprint *egoBpPtr = firstMatch(lib, egoIds);
    if (!egoBpPtr) { res.error = "The default vehicle is not in this simulator."; return res; }
    cc::ActorBlueprint egoBp = *egoBpPtr;
    if (egoBp.ContainsAttribute("role_name")) egoBp.SetAttribute("role_name", "hero");

    auto raise = [](cg::Transform t, float dz) { t.location.z += dz; return t; };
    cg::Transform egoStartTf = startTf;
    if (sc.startOffsetM != 0 || sc.startYawDeg != 0) {
      egoStartTf.location = cg::Location(plus(cg::Vector3D(startTf.location.x, startTf.location.y, startTf.location.z),
                                              scaled(right, sc.startOffsetM)));
      egoStartTf.rotation.yaw = static_cast<float>(startTf.rotation.yaw + sc.startYawDeg);
    }
    auto egoActor = world.TrySpawnActor(egoBp, raise(egoStartTf, 0.4f));
    if (!egoActor) { res.error = "Could not place the ego vehicle on the road."; return res; }
    spawned.push_back(egoActor);
    auto ego = std::static_pointer_cast<cc::Vehicle>(egoActor);
    if (opt.onEgoSpawned) opt.onEgoSpawned(unsigned(egoActor->GetId()));
    say(QString("Ego: %1 at %2 km/h.").arg(QString::fromStdString(egoBp.GetId())).arg(sc.egoKph));

    std::optional<carla::rpc::WeatherParameters> savedWeather;
    if (sc.night) {
      savedWeather = world.GetWeather();
      carla::rpc::WeatherParameters night = *savedWeather;
      night.sun_altitude_angle = -80.0f;
      world.SetWeather(night);
      ego->SetLightState(static_cast<cc::Vehicle::LightState>(
          static_cast<carla::rpc::VehicleLightState::flag_type>(carla::rpc::VehicleLightState::LightState::Position) |
          static_cast<carla::rpc::VehicleLightState::flag_type>(carla::rpc::VehicleLightState::LightState::LowBeam)));
      say("Night, low beams on.");
    }
    auto restoreWeather = [&]() { if (savedWeather) { try { world.SetWeather(*savedWeather); } catch (...) {} savedWeather.reset(); } };

    // --- targets -----------------------------------------------------------------------------
    std::vector<Target> targets;
    carla::SharedPtr<cc::BlueprintLibrary> walkerLib;
    for (const ActorSpec &a : sc.actors) {
      const cc::ActorBlueprint *bpPtr = nullptr;
      switch (a.kind) {
        case ActorKind::Car:        bpPtr = firstMatch(lib, {"vehicle.audi.a2", "vehicle.tesla.model3", "vehicle.toyota.prius", "vehicle.mini.cooper_s"}); break;
        case ActorKind::Cyclist:    bpPtr = firstMatch(lib, {"vehicle.diamondback.century", "vehicle.bh.crossbike", "vehicle.gazelle.omafiets"}); break;
        case ActorKind::Motorcycle: bpPtr = firstMatch(lib, {"vehicle.kawasaki.ninja", "vehicle.yamaha.yzf", "vehicle.harley-davidson.low_rider"}); break;
        case ActorKind::Pedestrian:
        case ActorKind::Child: {
          walkerLib = lib->Filter("walker.pedestrian.*");   // kept alive: bpPtr points into it
          for (const auto &w : *walkerLib) {
            const bool child = w.ContainsAttribute("age") && w.GetAttribute("age").GetValue() == "child";
            if ((a.kind == ActorKind::Child) == child) { bpPtr = &w; break; }
          }
          if (!bpPtr && !walkerLib->empty()) bpPtr = &*walkerLib->begin();
          break;
        }
      }
      if (!bpPtr) { say("A target blueprint is not in this simulator; the scenario cannot be played."); cleanup(); res.error = "Missing target blueprint."; return res; }
      cc::ActorBlueprint bp = *bpPtr;
      if (bp.ContainsAttribute("role_name")) bp.SetAttribute("role_name", "scenario_target");
      auto lane = (a.motion == Motion::JunctionOncoming && ftap) ? ftap->targetStart->GetTransform()
                                                                  : waypointAhead(startWp, a.aheadM)->GetTransform();
      cg::Transform tf = lane;
      tf.location = cg::Location(plus(cg::Vector3D(lane.location.x, lane.location.y, lane.location.z), scaled(right, a.lateralM)));
      // A car that crosses has to start on a road, not on grass or a building site (cyclists may start on the verge).
      if (a.motion == Motion::CrossAtTtc && a.kind == ActorKind::Car && !map->GetWaypoint(tf.location, false)) {
        say("This scenario needs a road to cross from, and there is none at that point of this map "
            "(it needs a junction; try another map).");
        cleanup(); res.error = "No road to cross from on this map."; return res;
      }
      if (a.motion == Motion::CrossAtTtc) {
        // Crossers face the way they will walk or drive.
        const double dirSign = a.crossToM > a.lateralM ? 1.0 : -1.0;
        tf.rotation.yaw = static_cast<float>(lane.rotation.yaw + (dirSign > 0 ? 90.0 : -90.0));
      }
      // A pedestrian at the roadside can clip a kerb or a tree: retry a little higher and a little nearer the lane.
      carla::SharedPtr<cc::Actor> actor;
      for (double inward : {0.0, 0.8, 1.6, 2.4}) {
        cg::Transform t2 = tf;
        const double sgn = a.lateralM >= 0 ? -1.0 : 1.0;
        t2.location = cg::Location(plus(cg::Vector3D(tf.location.x, tf.location.y, tf.location.z), scaled(right, sgn * inward)));
        for (float dz : {0.4f, 1.0f, 2.0f}) {
          actor = world.TrySpawnActor(bp, raise(t2, dz));
          if (actor) break;
        }
        if (actor) break;
      }
      if (!actor) {
        // Ask again the throwing way, to learn why the simulator refused.
        QString why = "no reason given";
        try { world.SpawnActor(bp, raise(tf, 0.5f)); } catch (const std::exception &e) { why = QString::fromLocal8Bit(e.what()); }
        say(QString("Could not place %1 %2 m ahead: %3").arg(QString::fromStdString(bp.GetId())).arg(a.aheadM, 0, 'f', 0).arg(why));
        cleanup(); res.error = "Could not place a target."; return res;
      }
      spawned.push_back(actor);
      Target t;
      t.spec = a; t.actor = actor;
      t.lanePoint = lane.location;
      t.walker = a.kind == ActorKind::Pedestrian || a.kind == ActorKind::Child;
      if (a.motion == Motion::JunctionOncoming && ftap) {
        t.dest = ftap->targetDest;
        t.tReach = dist2(lane.location, ftap->centre) / std::max(a.speedKph * kKph, 1.0);   // it is given its speed at the start, so it arrives when the ego does
      }
      t.speed = a.speedKph * kKph;
      targets.push_back(std::move(t));
    }

    // --- collision sensor --------------------------------------------------------------------
    std::atomic<bool> collided{false};
    carla::SharedPtr<cc::Sensor> sensor;
    if (const auto *sbp = lib->Find("sensor.other.collision")) {
      auto s = world.SpawnActor(*sbp, cg::Transform(), ego.get());
      spawned.push_back(s);
      sensor = std::static_pointer_cast<cc::Sensor>(s);
      sensor->Listen([&collided](carla::SharedPtr<carla::sensor::SensorData>) { collided = true; });
    }

    // --- recording (local only): a chase camera on the ego, frames to a temp folder, then ffmpeg ----
    const QString modeName = opt.manual ? "manual" : "l5";
    QString framesDir;
    std::atomic<int> frameNo{0};
    carla::SharedPtr<cc::Sensor> recCam;
    if (!opt.recordDir.isEmpty()) {
      QDir().mkpath(QString("%1/%2").arg(opt.recordDir, opt.recordFolder.isEmpty() ? categoryFolder(sc) : opt.recordFolder));
      framesDir = QString("%1/.frames-%2-%3").arg(opt.recordDir, sc.id, modeName);
      QDir(framesDir).removeRecursively();
      QDir().mkpath(framesDir);
      if (const auto *cbp = lib->Find("sensor.camera.rgb")) {
        cc::ActorBlueprint cb = *cbp;
        cb.SetAttribute("image_size_x", "1280");
        cb.SetAttribute("image_size_y", "720");
        cb.SetAttribute("fov", "90");
        cb.SetAttribute("sensor_tick", "0.05");
        auto cam = world.SpawnActor(cb, cg::Transform(cg::Location(-7.5f, 0.0f, 3.3f), cg::Rotation(-12.0f, 0.0f, 0.0f)), ego.get());
        spawned.push_back(cam);
        recCam = std::static_pointer_cast<cc::Sensor>(cam);
        recCam->Listen([&frameNo, framesDir](carla::SharedPtr<carla::sensor::SensorData> data) {
          auto img = std::static_pointer_cast<carla::sensor::data::Image>(data);
          if (!img || img->GetWidth() == 0) return;
          QImage qi(static_cast<int>(img->GetWidth()), static_cast<int>(img->GetHeight()), QImage::Format_RGB32);
          const size_t row = static_cast<size_t>(img->GetWidth()) * 4u;
          const uchar *src = reinterpret_cast<const uchar *>(&(*img)[0]);
          for (int y = 0; y < qi.height(); ++y) std::memcpy(qi.scanLine(y), src + static_cast<size_t>(y) * row, row);
          qi.save(QString("%1/f_%2.jpg").arg(framesDir).arg(frameNo.fetch_add(1), 5, 10, QChar('0')), "JPG", 92);
        });
        say("Recording to " + opt.recordDir + " (stays on this computer).");
      } else {
        say("This simulator has no RGB camera; the run is not recorded.");
      }
    }

    // --- driver ------------------------------------------------------------------------------
#ifdef STUDIO_ADAS_HAS_NAV_AGENTS
    std::unique_ptr<carla::agents::navigation::BehaviorAgent> agent;
#endif
    const bool scripted = !opt.manual && sc.script != EgoScript::None;
    if (scripted) {
      say("The test drives the vehicle with its own input.");
    } else if (!opt.manual) {
#ifdef STUDIO_ADAS_HAS_NAV_AGENTS
      agent = std::make_unique<carla::agents::navigation::BehaviorAgent>(
          ego, carla::agents::navigation::BehaviorAgent::Behavior::Normal);
      agent->SetTargetSpeed(static_cast<float>(sc.egoKph));
      if (destination) agent->SetDestination(*destination);
      say("The SAE L5 driver is driving.");
#else
      say("This client library has no navigation agents, so there is no L5 driver; use manual mode.");
      cleanup(); res.error = "No L5 driver in this build."; return res;
#endif
    } else {
      if (opt.onEgoReady) opt.onEgoReady();
      say("Manual: drive the hero vehicle with your controller. The run ends after "
          + QString::number(sc.durationS, 'f', 0) + " s, or when you stop after the targets.");
    }

    // Route scenarios start slowly and let the driver pick up speed, unless they start off-line (a drift test needs
    // its speed); the others start at their test speed.
    ego->SetTargetVelocity(scaled(fwd, (sc.script == EgoScript::PedalMisapplication ? 0.0 : (sc.route && sc.startYawDeg == 0 && sc.startOffsetM == 0) ? std::min(sc.egoKph, 15.0) : sc.egoKph) * kKph));
    for (auto &t : targets) {
      if (t.spec.motion == Motion::Parked || t.spec.motion == Motion::JunctionOncoming) {
        if (!t.walker) { cc::Vehicle::Control c; c.hand_brake = true; std::static_pointer_cast<cc::Vehicle>(t.actor)->ApplyControl(c); }
      } else if (!t.walker && t.spec.motion != Motion::CrossAtTtc) {
        t.actor->SetTargetVelocity(scaled(fwd, t.speed));
      }
    }

    // --- play --------------------------------------------------------------------------------
    double firstTime = -1, lastTime = 0, lastLog = -10, stoppedFor = 0, lastEgoSpeed = sc.egoKph * kKph;
    double scriptPeakYaw = 0, brakeStartedAt = -1, scriptDoneAt = -1, laneDevNow = 0;
    cg::Location brakeStartLoc;
    constexpr double kSineT = 1.0 / 0.7, kDwell = 0.5, kSteerAmp = 0.45;
    const double steerEnd = 1.0 + kSineT + kDwell;                 // when the steering input is complete
    double furthest = 0, driven = 0;
    std::optional<cg::Location> lastLoc;
    for (const auto &t : targets) furthest = std::max(furthest, t.spec.aheadM);
    bool wasCollided = false;
    double impactMs = 0;

    while (!cancelled()) {
      const auto snap = world.WaitForTick(std::chrono::seconds(10));
      const double now = snap.GetTimestamp().elapsed_seconds;
      if (firstTime < 0) { firstTime = now; lastTime = now; }
      const double t = now - firstTime;
      const double dt = std::max(0.0, now - lastTime);
      lastTime = now;

      const cg::Transform egoTf = ego->GetTransform();
      const double egoSpeed = norm(ego->GetVelocity());
      const double progress = dot2(cg::Vector3D(egoTf.location.x - startTf.location.x, egoTf.location.y - startTf.location.y, 0), fwd);

      if (lastLoc) driven += dist2(*lastLoc, egoTf.location);
      lastLoc = egoTf.location;

      // targets
      double minGap = -1;
      for (auto &tg : targets) {
        const cg::Transform tt = tg.actor->GetTransform();
        const double lateralNow = dot2(cg::Vector3D(tt.location.x - tg.lanePoint.x, tt.location.y - tg.lanePoint.y, 0), right);
        switch (tg.spec.motion) {
          case Motion::Parked: break;
          case Motion::Constant:
          case Motion::AlongRoad:
            if (tg.walker) std::static_pointer_cast<cc::Walker>(tg.actor)->ApplyControl(cc::Walker::Control(fwd, static_cast<float>(tg.speed), false));
            else tg.actor->SetTargetVelocity(scaled(fwd, tg.speed));
            break;
          case Motion::BrakeAfter:
            if (t >= tg.spec.startS) tg.speed = std::max(0.0, tg.speed - tg.spec.param * dt);
            tg.actor->SetTargetVelocity(scaled(fwd, tg.speed));
            break;
          case Motion::CrossAtTtc: {
            const double toConflict = dist2(egoTf.location, tg.lanePoint);
            if (!tg.started && toConflict / std::max(egoSpeed, 1.0) <= tg.spec.param) { tg.started = true; tg.startedAt = t; }
            const double dirSign = tg.spec.crossToM > tg.spec.lateralM ? 1.0 : -1.0;
            const bool arrived = (dirSign > 0) ? lateralNow >= tg.spec.crossToM : lateralNow <= tg.spec.crossToM;
            if (tg.started && !arrived) {
              if (tg.walker) std::static_pointer_cast<cc::Walker>(tg.actor)->ApplyControl(cc::Walker::Control(scaled(right, dirSign), static_cast<float>(tg.speed), false));
              else tg.actor->SetTargetVelocity(scaled(right, dirSign * tg.speed));
            } else if (tg.started && arrived && tg.walker) {
              std::static_pointer_cast<cc::Walker>(tg.actor)->ApplyControl(cc::Walker::Control(cg::Vector3D(0, 0, 0), 0.0f, false));
            }
            break;
          }
          case Motion::JunctionOncoming: {
#ifdef STUDIO_ADAS_HAS_NAV_AGENTS
            auto vehicle = std::static_pointer_cast<cc::Vehicle>(tg.actor);
            if (!tg.started && ftap && dist2(egoTf.location, ftap->centre) / std::max(egoSpeed, 1.0) <= tg.tReach) {
              tg.started = true; tg.startedAt = t;
              tg.agent = std::make_shared<carla::agents::navigation::BehaviorAgent>(
                  vehicle, carla::agents::navigation::BehaviorAgent::Behavior::Normal);
              tg.agent->SetTargetSpeed(static_cast<float>(tg.spec.speedKph));
              tg.agent->SetDestination(tg.dest);
              vehicle->ApplyControl(cc::Vehicle::Control());            // release the hand brake
              vehicle->SetTargetVelocity(scaled(vehicle->GetTransform().GetForwardVector(), tg.spec.speedKph * kKph));
              say("The oncoming car sets off.");
            }
            if (tg.agent && !tg.agent->Done()) vehicle->ApplyControl(tg.agent->RunStep());
#endif
            break;
          }
          case Motion::CutIn:
          case Motion::CutOut: {
            const double span = std::max(tg.spec.param, 0.5);
            const double toward = tg.spec.motion == Motion::CutIn ? -(tg.spec.lateralM >= 0 ? 1.0 : -1.0) : -1.0;
            const double lat = (t >= tg.spec.startS && t < tg.spec.startS + span) ? toward * 3.5 / span : 0.0;
            tg.actor->SetTargetVelocity(plus(scaled(fwd, tg.speed), scaled(right, lat)));
            break;
          }
        }
        if (tg.spec.occluder) continue;
        const double gap = std::max(0.0, dist2(egoTf.location, tt.location)
                                          - reach(egoTf, ego->GetBoundingBox().extent, tt.location)
                                          - reach(tt, tg.actor->GetBoundingBox().extent, egoTf.location));
        minGap = minGap < 0 ? gap : std::min(minGap, gap);
      }
      if (minGap >= 0) res.minGapM = res.minGapM < 0 ? minGap : std::min(res.minGapM, minGap);

      // route metrics
      // Inside a junction the nearest lane centre belongs to some other path, so only straight road is scored.
      if (auto w = map->GetWaypoint(egoTf.location); w && !w->IsJunction()) {
        const double dev = dist2(egoTf.location, w->GetTransform().location);
        laneDevNow = dev;
        res.maxLaneDevM = std::max(res.maxLaneDevM, dev);
        if (t > 12.0) res.settledDevM = std::max(res.settledDevM, dev);
      }
      if (t > 8.0) res.maxOverLimitKph = std::max(res.maxOverLimitKph, egoSpeed / kKph - ego->GetSpeedLimit());   // after it has settled

      // driver
#ifdef STUDIO_ADAS_HAS_NAV_AGENTS
      if (agent) {
        if (agent->Done()) { say("The L5 driver reached its destination."); break; }
        ego->ApplyControl(agent->RunStep());
      }
#endif
      if (scripted) {
        cc::Vehicle::Control c;
        if (sc.script == EgoScript::SineWithDwell) {
          const double p = t - 1.0;
          if (p > 0 && t < steerEnd) {
            if (p < 0.75 * kSineT) c.steer = static_cast<float>(kSteerAmp * std::sin(2.0 * M_PI * p / kSineT));
            else if (p < 0.75 * kSineT + kDwell) c.steer = static_cast<float>(-kSteerAmp);
            else c.steer = static_cast<float>(-kSteerAmp * std::cos(2.0 * M_PI * (p - 0.75 * kSineT - kDwell) / kSineT));
          }
          const double yaw = std::fabs(double(ego->GetAngularVelocity().z));
          if (t >= 1.0 && t <= steerEnd) scriptPeakYaw = std::max(scriptPeakYaw, yaw);
          if (t >= steerEnd + 1.0 && res.yawRatio1 < 0 && scriptPeakYaw > 1e-6) res.yawRatio1 = yaw / scriptPeakYaw;
          if (t >= steerEnd + 1.75 && res.yawRatio2 < 0 && scriptPeakYaw > 1e-6) { res.yawRatio2 = yaw / scriptPeakYaw; scriptDoneAt = t; }
        } else if (sc.script == EgoScript::FullBrake) {
          if (t >= 1.0) {
            c.brake = 1.0f;
            if (brakeStartedAt < 0) { brakeStartedAt = t; brakeStartLoc = egoTf.location; }
            if (egoSpeed < 0.3) { res.stopDistM = dist2(brakeStartLoc, egoTf.location); scriptDoneAt = t; }
          }
        } else if (sc.script == EgoScript::PedalMisapplication) {
          if (t >= 1.0) c.throttle = 1.0f;
        }
        ego->ApplyControl(c);
        if (scriptDoneAt >= 0) { say("The test input is complete."); break; }
      }
      // keep the simulator window on the action
      try {
        auto spec = world.GetSpectator();
        cg::Transform st = egoTf;
        st.location = cg::Location(plus(cg::Vector3D(egoTf.location.x, egoTf.location.y, egoTf.location.z),
                                        plus(scaled(egoTf.GetForwardVector(), -9.0), cg::Vector3D(0, 0, 3.8))));
        st.rotation.pitch = -14.0f;
        spec->SetTransform(st);
      } catch (...) {}

      if (collided && !wasCollided) { wasCollided = true; impactMs = lastEgoSpeed; say(QString("Collision at %1 km/h.").arg(impactMs / kKph, 0, 'f', 1)); }
      lastEgoSpeed = egoSpeed;
      if (t - lastLog >= 2.0) {
        lastLog = t;
        say(QString("t=%1 s  speed %2 km/h  closest gap %3 m%4").arg(t, 0, 'f', 1).arg(egoSpeed / kKph, 0, 'f', 0)
                .arg(res.minGapM < 0 ? QString("-") : QString::number(res.minGapM, 'f', 1))
                .arg(sc.route ? QString("  lane offset %1 m").arg(laneDevNow, 0, 'f', 2) : QString()));
      }

      res.durationS = t;
      stoppedFor = (egoSpeed < 0.4 && t > 4.0) ? stoppedFor + dt : 0.0;
      if (t >= sc.durationS) break;
      if (!sc.route && !sc.junction && sc.script == EgoScript::None && stoppedFor >= 2.5) { say("The ego has stopped."); break; }
      if (!sc.route && !sc.junction && !targets.empty() && sc.script == EgoScript::None && progress > furthest + 18.0) { say("The ego has passed the targets."); break; }
      if (wasCollided && egoSpeed < 0.5) break;
    }

    // --- verdict -----------------------------------------------------------------------------
    res.ran = true;
    res.collided = wasCollided;
    res.impactKph = impactMs / kKph;
    if (res.collided) {
      const double reduced = sc.egoKph - res.impactKph;
      res.pass = false;
      res.verdict = QString("FAIL: collision at %1 km/h (%2 km/h less than the start speed).")
                        .arg(res.impactKph, 0, 'f', 1).arg(std::max(0.0, reduced), 0, 'f', 1);
    } else if (sc.route && driven < 100.0) {
      res.pass = false;
      res.verdict = QString("INCONCLUSIVE: the ego drove only %1 m (it may have been held at a light); nothing to score.").arg(driven, 0, 'f', 0);
    } else if (sc.script == EgoScript::SineWithDwell) {
      if (res.yawRatio1 < 0 || res.yawRatio2 < 0) { res.pass = false; res.verdict = "INCONCLUSIVE: the steering input did not complete."; }
      else {
        res.pass = res.yawRatio1 <= 0.35 && res.yawRatio2 <= 0.20;
        res.verdict = QString("%1: yaw rate %2% of its peak after 1.0 s (limit 35%) and %3% after 1.75 s (limit 20%).")
                          .arg(res.pass ? "PASS" : "FAIL").arg(res.yawRatio1 * 100, 0, 'f', 0).arg(res.yawRatio2 * 100, 0, 'f', 0);
      }
    } else if (sc.script == EgoScript::FullBrake) {
      if (res.stopDistM < 0) { res.pass = false; res.verdict = "INCONCLUSIVE: the vehicle did not come to a stop in time."; }
      else {
        res.pass = res.stopDistM <= 70.0;
        res.verdict = QString("%1: stopped in %2 m from 100 km/h (limit 70 m).").arg(res.pass ? "PASS" : "FAIL").arg(res.stopDistM, 0, 'f', 1);
      }
    } else if (sc.script == EgoScript::PedalMisapplication) {
      res.pass = true;
      res.verdict = "PASS: the car did not hit the obstacle with the accelerator floored.";
    } else if (sc.id == "lane-keep") {
      res.pass = res.maxLaneDevM <= 1.6 && res.settledDevM <= 0.35;
      res.verdict = QString("%1: off-centre by at most %2 m, and %3 m once settled (limit 0.35 m).")
                        .arg(res.pass ? "PASS" : "FAIL").arg(res.maxLaneDevM, 0, 'f', 2).arg(res.settledDevM, 0, 'f', 2);
    } else if (sc.night) {
      res.pass = true;
      res.verdict = QString("PASS: drove %1 m at night with the low beams on, no collision.").arg(driven, 0, 'f', 0);
    } else if (sc.id == "speed-limit") {
      res.pass = res.maxOverLimitKph <= 5.0;
      res.verdict = QString("%1: at most %2 km/h over the posted limit.").arg(res.pass ? "PASS" : "FAIL").arg(std::max(0.0, res.maxOverLimitKph), 0, 'f', 1);
    } else {
      res.pass = true;
      res.verdict = QString("PASS: no collision, closest gap %1 m.").arg(res.minGapM < 0 ? 0.0 : res.minGapM, 0, 'f', 2);
    }
    say(res.verdict);
    restoreWeather();

    if (recCam) {
      try { recCam->Stop(); } catch (...) {}
      std::this_thread::sleep_for(std::chrono::milliseconds(600));   // let the last frames land
      const QString mapBase = QString::fromStdString(map->GetName()).section('/', -1);
      const QString folder = opt.recordFolder.isEmpty() ? categoryFolder(sc) : opt.recordFolder;
      const QString fileBase = opt.recordName.isEmpty()
          ? videoBase(sc, opt.manual, mapBase, res.pass)
          : QString("%1_%2_%3_%4").arg(opt.recordName, opt.manual ? "my-controller" : "l5-driver", slug(mapBase), res.pass ? "pass" : "fail");
      const QString base = QString("%1/%2/%3").arg(opt.recordDir, folder, fileBase);
      const QString out = base + ".mp4";
      QString ff = QStandardPaths::findExecutable("ffmpeg");
      for (const char *c : {"/opt/homebrew/bin/ffmpeg", "/usr/local/bin/ffmpeg"})
        if (ff.isEmpty() && QFileInfo::exists(c)) ff = c;
      if (frameNo.load() < 2) {
        say("No frames were recorded.");
      } else if (ff.isEmpty()) {
        say(QString("ffmpeg not found; the %1 frames stay in %2").arg(frameNo.load()).arg(framesDir));
        framesDir.clear();
      } else {
        QProcess p;
        p.start(ff, {"-y", "-loglevel", "error", "-framerate", "20", "-i", framesDir + "/f_%05d.jpg",
                     "-c:v", "libx264", "-pix_fmt", "yuv420p", "-crf", "23", out});
        p.waitForFinished(300000);
        if (p.exitCode() == 0) say("Video: " + out); else say("ffmpeg failed: " + QString::fromLocal8Bit(p.readAllStandardError()).trimmed());
      }
      if (!framesDir.isEmpty()) QDir(framesDir).removeRecursively();
      QJsonObject j;
      j["scenario"] = sc.id; j["mode"] = modeName; j["pass"] = res.pass; j["collided"] = res.collided;
      j["impact_kph"] = res.impactKph; j["min_gap_m"] = res.minGapM; j["max_lane_dev_m"] = res.maxLaneDevM;
      j["max_over_limit_kph"] = res.maxOverLimitKph; j["duration_s"] = res.durationS; j["verdict"] = res.verdict;
      j["map"] = mapBase;
      if (res.stopDistM >= 0) j["stop_distance_m"] = res.stopDistM;
      if (res.yawRatio1 >= 0) { j["yaw_ratio_1_00s"] = res.yawRatio1; j["yaw_ratio_1_75s"] = res.yawRatio2; }
      if (sc.route) j["settled_lane_dev_m"] = res.settledDevM;
      if (!opt.variantNote.isEmpty()) j["variant"] = opt.variantNote;
      QFile jf(base + ".json");
      if (jf.open(QIODevice::WriteOnly)) jf.write(QJsonDocument(j).toJson());
      writeVideoIndex(opt.recordDir);
    }
  } catch (const std::exception &e) {
    res.error = QString("Simulator error: %1").arg(e.what());
  } catch (...) {
    res.error = "Unknown simulator error.";
  }
  cleanup();
  return res;
}

#endif  // CARLA_STUDIO_WITH_LIBCARLA

}  // namespace studio::testplans::adas
