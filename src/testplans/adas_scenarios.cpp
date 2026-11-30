// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "testplans/adas_scenarios.h"
#include "testplans/test_plans.h"

#include <algorithm>

#include <QHash>
#include <QSet>

namespace studio::testplans::adas {

namespace {

ActorSpec actor(ActorKind k, Motion m, double ahead, double lateral, double kph,
                double param = 0, double startS = 0, double crossTo = 0)
{
  ActorSpec a;
  a.kind = k; a.motion = m; a.aheadM = ahead; a.lateralM = lateral; a.speedKph = kph;
  a.param = param; a.startS = startS; a.crossToM = crossTo;
  return a;
}

ActorSpec occluderCar(double ahead, double lateral)
{
  ActorSpec a = actor(ActorKind::Car, Motion::Parked, ahead, lateral, 0);
  a.occluder = true;
  return a;
}

QList<Scenario> build()
{
  using K = ActorKind;
  using M = Motion;
  QList<Scenario> s;

  auto add = [&s](const QString &id, const QString &title, const QString &summary,
                  double egoKph, double straightM, double durationS, QList<ActorSpec> actors,
                  bool route = false, bool junction = false) {
    Scenario sc;
    sc.id = id; sc.title = title; sc.summary = summary;
    sc.egoKph = egoKph; sc.straightM = straightM; sc.durationS = durationS;
    sc.route = route; sc.junction = junction; sc.actors = std::move(actors);
    s.append(sc);
  };

  add("ccr-stationary", "Car-to-car rear, stationary target (CCRs)",
      "The ego closes at 50 km/h on a stopped car in its lane (the protocol sweeps 10 to 50 km/h; 50 is shown).",
      50, 240, 30, {actor(K::Car, M::Parked, 160, 0, 0)});
  add("ccr-moving", "Car-to-car rear, slower target (CCRm)",
      "The ego closes at 50 km/h on a car driving 20 km/h in its lane (the protocol sweeps the ego from 30 to 70 km/h; 50 is shown).",
      50, 240, 35, {actor(K::Car, M::Constant, 100, 0, 20)});
  add("ccr-braking", "Car-to-car rear, braking target (CCRb)",
      "Both drive 50 km/h, 40 m apart; the lead car brakes at 2 m/s2 until it stops (one of the protocol's four gap and braking combinations).",
      50, 260, 35, {actor(K::Car, M::BrakeAfter, 40, 0, 50, 2.0, 3.0)});
  add("ccr-braking-close", "Car-to-car rear, hard-braking target, short gap",
      "Both drive 50 km/h, 12 m apart; the lead car brakes at 6 m/s2 until it stops (one of the protocol's four gap and braking combinations).",
      50, 260, 30, {actor(K::Car, M::BrakeAfter, 12, 0, 50, 6.0, 3.0)});
  add("ftap", "Front turn-across-path",
      "At a junction the ego turns left across an oncoming car driving 45 km/h; the ego starts at 15 km/h.",
      15, 30, 30, {actor(K::Car, M::JunctionOncoming, 60, 0, 45)}, false, true);
  add("ped-far", "Pedestrian crossing from the far side",
      "An adult walks across from the far (left) side at 5 km/h; the ego drives 40 km/h.",
      40, 200, 25, {actor(K::Pedestrian, M::CrossAtTtc, 60, -4.5, 5, 4.0, 0, 4.5)});
  add("ped-near", "Pedestrian crossing from the near side",
      "An adult walks across from the near (right) side at 5 km/h; the ego drives 40 km/h.",
      40, 200, 25, {actor(K::Pedestrian, M::CrossAtTtc, 60, 4.5, 5, 4.0, 0, -4.5)});
  add("ped-child-obstructed", "Child running out from behind a parked car",
      "A child steps out from behind a parked car on the right at 5 km/h; the ego drives 40 km/h.",
      40, 200, 25, {occluderCar(60, 3.4),
                    actor(K::Child, M::CrossAtTtc, 60, 4.8, 5, 2.5, 0, -4.5)});
  add("ped-longitudinal", "Pedestrian walking along the lane",
      "An adult walks away from the ego along the edge of its lane at 5 km/h; the ego drives 40 km/h.",
      40, 220, 30, {actor(K::Pedestrian, M::AlongRoad, 80, 1.4, 5)});

  add("cyc-far", "Cyclist crossing from the far side",
      "A cyclist crosses from the far (left) side at 15 km/h; the ego drives 50 km/h.",
      50, 220, 25, {actor(K::Cyclist, M::CrossAtTtc, 70, -4.5, 15, 3.5, 0, 4.5)});
  add("cyc-near", "Cyclist crossing from the near side",
      "A cyclist crosses from the near (right) side at 15 km/h; the ego drives 50 km/h.",
      50, 220, 25, {actor(K::Cyclist, M::CrossAtTtc, 70, 4.5, 15, 3.5, 0, -4.5)});
  add("cyc-longitudinal", "Cyclist riding ahead in the lane",
      "A cyclist rides 15 km/h in the ego's lane; the ego drives 50 km/h.",
      50, 260, 30, {actor(K::Cyclist, M::AlongRoad, 90, 1.2, 15)});

  add("ptw-stationary", "Powered two-wheeler, stationary",
      "The ego closes at 50 km/h on a stopped motorcycle in its lane.",
      50, 240, 30, {actor(K::Motorcycle, M::Parked, 160, 0, 0)});
  add("ptw-moving", "Powered two-wheeler, slower",
      "The ego closes at 50 km/h on a motorcycle riding 20 km/h in its lane.",
      50, 240, 35, {actor(K::Motorcycle, M::Constant, 100, 0, 20)});

  add("lane-keep", "Lane keeping, starting off-centre",
      "The ego starts 0.8 m right of its lane centre and turned 3 degrees; the run scores how it recovers.",
      50, 0, 45, {}, true);
  s.last().startOffsetM = 0.8;
  s.last().startYawDeg = 3.0;
  add("speed-limit", "Speed assistance on a route",
      "The ego drives a route; the run scores how far it goes over the posted speed limit.",
      90, 0, 45, {}, true);

  add("esc-sine-dwell", "Stability control, sine with dwell",
      "The ego coasts at 80 km/h, then a 0.7 Hz sine-with-dwell steering input; the yaw rate has to die away.",
      80, 250, 14, {});
  s.last().script = EgoScript::SineWithDwell;
  add("brake-stop-100", "Service brake stopping distance from 100 km/h",
      "The ego coasts at 100 km/h, then brakes as hard as it can; the run measures how far it takes to stop.",
      100, 250, 20, {});
  s.last().script = EgoScript::FullBrake;
  add("pedal-misapplication", "Pedal misapplication with an obstacle ahead",
      "From rest with a stopped car 10 m ahead, the accelerator is floored instead of the brake.",
      5, 60, 10, {actor(K::Car, M::Parked, 10, 0, 0)});
  s.last().script = EgoScript::PedalMisapplication;
  add("night-drive", "Night driving with the headlights on",
      "The ego drives a route at night with its low beams; the run scores collisions and lane keeping.",
      40, 0, 45, {}, true);
  s.last().night = true;

  add("cut-in", "Cut-in from the adjacent lane",
      "A car in the left lane cuts into the ego's lane 25 m ahead; the ego drives 60 km/h.",
      60, 260, 30, {actor(K::Car, M::CutIn, 25, -3.5, 40, 3.0, 2.0)});
  add("cut-out", "Cut-out revealing a stopped car",
      "The lead car swerves out of the lane and reveals a stopped car; the ego drives 60 km/h.",
      60, 300, 35, {actor(K::Car, M::CutOut, 40, 0, 50, 2.0, 3.0),
                    actor(K::Car, M::Parked, 120, 0, 0)});
  add("blind-spot", "Vehicle alongside in the blind spot",
      "A car drives alongside in the right lane at the ego's speed; the ego keeps its lane.",
      50, 240, 25, {actor(K::Car, M::Constant, 0, 3.5, 50)});

  return s;
}

struct Entry { QStringList ids; QString reason; };

const QStringList kCcr    = {"ccr-stationary", "ccr-moving", "ccr-braking", "ccr-braking-close"};
const QStringList kPed    = {"ped-far", "ped-near", "ped-child-obstructed", "ped-longitudinal"};
const QStringList kCyc    = {"cyc-far", "cyc-near", "cyc-longitudinal"};

const QString kCrash   = "A crash or impact test on a rig or dummy, not something a driving simulation shows.";
const QString kImpact  = "An impactor or headform test on the car body, not a driving scenario.";

QStringList join(std::initializer_list<QStringList> parts)
{
  QStringList out;
  for (const QStringList &p : parts) out << p;
  return out;
}

QHash<QString, Entry> buildMap()
{
  QHash<QString, Entry> m;
  auto demo = [&m](const char *region, const char *name, const QStringList &ids) {
    m.insert(QString(region) + "|" + name, {ids, QString()});
  };
  auto none = [&m](const char *region, const char *name, const QString &why) {
    m.insert(QString(region) + "|" + name, {QStringList(), why});
  };

  demo("euro-ncap", "AEB Car-to-Car Rear (CCR)", kCcr);
  demo("euro-ncap", "AEB Car-to-Car Front Turn-Across-Path (FTAP)", {"ftap"});
  demo("euro-ncap", "AEB Vulnerable Road User (VRU) - Pedestrian", kPed);
  demo("euro-ncap", "AEB VRU - Cyclist", kCyc);
  demo("euro-ncap", "AEB VRU - Powered Two-Wheeler", {"ptw-stationary", "ptw-moving"});
  demo("euro-ncap", "Lane Support Systems (LSS) - LKA / LDW / ELK", {"lane-keep"});
  demo("euro-ncap", "Speed Assist Systems (SAS)", {"speed-limit"});
  none("euro-ncap", "Full-Width Frontal Crash", kCrash);
  none("euro-ncap", "Mobile Progressive Deformable Barrier (MPDB) Frontal Crash", kCrash);
  none("euro-ncap", "Side Impact - Barrier / Pole", kCrash);
  none("euro-ncap", "Whiplash", "A seat and head-restraint test on a rig, not a driving scenario.");
  none("euro-ncap", "Driver State Monitoring (DSM)", "Needs a driver-facing camera and a real driver, which a simulation of the road does not have.");

  demo("nhtsa", "FMVSS-126 - Electronic Stability Control", {"esc-sine-dwell"});
  demo("nhtsa", "FMVSS-135 - Light Vehicle Brake Systems", {"brake-stop-100"});
  none("nhtsa", "FMVSS-111 - Rear Visibility", "A measurement of what the rear camera or mirrors show, not a driving scenario.");
  none("nhtsa", "FMVSS-138 - Tire Pressure Monitoring", "A tyre-pressure warning; the simulator has no tyre pressure.");
  demo("nhtsa", "FMVSS-127 - Automatic Emergency Braking", join({kCcr, kPed}));
  none("nhtsa", "FMVSS-208 - Occupant Crash Protection", kCrash);
  none("nhtsa", "FMVSS-214 - Side Impact Protection", kCrash);
  none("nhtsa", "NCAP - Frontal Crash", kCrash);
  none("nhtsa", "NCAP - Side Crash (MDB / Pole)", kCrash);
  none("nhtsa", "NCAP - Rollover Resistance", "A static measurement of the vehicle, not a driving scenario.");
  demo("nhtsa", "AEB - Pedestrian (NCAP 2024+)", kPed);
  demo("nhtsa", "NCAP - Forward Collision Warning (FCW)", {"ccr-stationary", "ccr-moving", "ccr-braking"});
  demo("nhtsa", "NCAP - Crash Imminent Braking (CIB)", {"ccr-stationary", "ccr-moving", "ccr-braking-close"});
  demo("nhtsa", "NCAP - Dynamic Brake Support (DBS)", {"ccr-braking", "ccr-braking-close"});
  demo("nhtsa", "NCAP - Blind Spot Warning / Intervention (BSW / BSI)", {"blind-spot"});
  demo("nhtsa", "NCAP - Lane Departure Warning / Lane Keeping Support (LDW / LKS)", {"lane-keep"});

  demo("iihs", "Front Crash Prevention - Vehicle-to-Vehicle", {"ccr-stationary", "ccr-moving", "ccr-braking"});
  demo("iihs", "Front Crash Prevention - Vehicle-to-Pedestrian", {"ped-far", "ped-near"});
  none("iihs", "Moderate Overlap Frontal", kCrash);
  none("iihs", "Small Overlap Frontal", kCrash);
  none("iihs", "Side Impact", kCrash);
  none("iihs", "Roof Strength", kCrash);
  demo("iihs", "Headlights", {"night-drive"});

  none("c-ncap", "Occupant Protection", kCrash);
  none("c-ncap", "Vulnerable Road User Protection", kImpact);
  demo("c-ncap", "Active Safety - AEB", join({kCcr, kPed, kCyc}));
  demo("c-ncap", "Active Safety - Lane Support", {"lane-keep"});

  none("jncap", "Collision Safety Performance", kCrash);
  demo("jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", {"ccr-stationary", "ccr-moving", "ccr-braking", "ped-far", "ped-near", "ped-child-obstructed", "ftap"});
  demo("jncap", "Preventive Safety - Lane Departure Prevention", {"lane-keep"});
  demo("jncap", "Pedal Misapplication Acceleration Control", {"pedal-misapplication"});

  none("ancap", "Adult Occupant Protection", kCrash);
  none("ancap", "Child Occupant Protection", kCrash);
  none("ancap", "Vulnerable Road User Protection", kImpact);
  demo("ancap", "Safety Assist", join({kCcr, kPed, kCyc, {"lane-keep", "speed-limit"}}));

  none("kncap", "Crashworthiness", kCrash);
  none("kncap", "Pedestrian Protection", kImpact);
  demo("kncap", "Active Safety - AEB / LKAS", join({{"ccr-stationary", "ccr-moving", "ped-far"}, {"lane-keep"}}));

  none("bharat-ncap", "Adult Occupant Protection", kCrash);
  none("bharat-ncap", "Child Occupant Protection", kCrash);
  demo("bharat-ncap", "Safety Assist Technologies", {"esc-sine-dwell"});

  none("asean-ncap", "Adult Occupant Protection", kCrash);
  none("asean-ncap", "Child Occupant Protection", kCrash);
  demo("asean-ncap", "Safety Assist", {"ccr-stationary", "ccr-moving", "blind-spot", "lane-keep"});
  none("asean-ncap", "Motorcycle Safety", "Rider-assistance systems on the motorcycle itself (such as ABS), not a car driving scenario.");

  none("latin-ncap", "Adult Occupant Protection", kCrash);
  none("latin-ncap", "Child Occupant Protection", kCrash);
  none("latin-ncap", "Pedestrian Protection", kImpact);
  demo("latin-ncap", "Safety Assist - AEB / LSS", {"ccr-stationary", "ccr-moving", "ped-far", "lane-keep"});

  demo("unece", "R79 - Steering Equipment", {"lane-keep"});
  demo("unece", "R152 - Advanced Emergency Braking System (AEBS), M1/N1", {"ccr-stationary", "ccr-moving", "ccr-braking", "ped-far"});
  demo("unece", "R157 - Automated Lane Keeping Systems (ALKS)", {"cut-in", "cut-out", "ccr-stationary", "ccr-braking-close", "ped-near", "lane-keep"});
  demo("unece", "R171 - Driver Control Assistance Systems (DCAS)", {"lane-keep", "ccr-moving", "cut-in"});
  return m;
}

}  // namespace

const QList<Scenario> &scenarios()
{
  static const QList<Scenario> k = build();
  return k;
}

const Scenario *scenario(const QString &id)
{
  for (const Scenario &s : scenarios()) if (s.id == id) return &s;
  return nullptr;
}

Demo demoFor(const QString &regionId, const QString &protocolName)
{
  static const QHash<QString, Entry> k = buildMap();
  const auto it = k.constFind(regionId + "|" + protocolName);
  if (it == k.constEnd()) return {QStringList(), "Not classified yet."};
  return {it->ids, it->reason};
}

// ---- per-standard variants ----------------------------------------------------------------------------------

namespace {

struct Row {
  QString region, protocol, scenario, label;
  double ego = -1, target = -1, gap = -1, param = -1, yaw = -1000, offset = -1000;
  bool published = false;
  QString source;
};

constexpr double kNoOverride = -1000;

// Euro NCAP's numbers, as published in its protocols and mirrored by ANCAP and Latin NCAP. The pairing of
// ego speed ranges with the pedestrian tests was flattened in the extracted text, so the ego speeds used
// are values inside the published ranges.
const char *kC2c = "Euro NCAP AEB Car-to-Car protocol v4.3.1 (CCRs 10-50 km/h, CCRm 30-80, CCRb 50/50 with 12 or 40 m and -2 or -6 m/s2)";
const char *kVru = "Euro NCAP AEB/LSS VRU protocol v4.5.1 (pedestrian 5 or 8 km/h, cyclist 10-20 km/h; ego within the published 10-60 km/h)";
const char *kLss = "Euro NCAP Lane Support protocol v4.3 (72 km/h, lateral velocity 0.2-0.6 m/s)";

void add(QList<Row> &r, const char *region, const char *protocol, const char *scenario, const char *label,
         double ego, double target, double gap, double param, bool published, const QString &source,
         double yaw = kNoOverride, double offset = kNoOverride)
{
  Row x;
  x.region = region; x.protocol = protocol; x.scenario = scenario; x.label = label;
  x.ego = ego; x.target = target; x.gap = gap; x.param = param; x.yaw = yaw; x.offset = offset;
  x.published = published; x.source = source;
  r.append(x);
}

// The car-to-car, pedestrian, cyclist and lane rows of the Euro NCAP family (Euro NCAP itself, ANCAP, Latin NCAP).
void addEuroFamily(QList<Row> &r, const char *region, const char *protocol, bool stationary, bool moving, bool braking,
                   bool vru, bool lane, const QString &origin)
{
  const bool euro = QString(region) == "euro-ncap";
  const QString c2c = euro ? kC2c : origin + ": " + kC2c, v = euro ? kVru : origin + ": " + kVru, l = euro ? kLss : origin + ": " + kLss;
  if (stationary) add(r, region, protocol, "ccr-stationary", "ccrs-50-kph", 50, -1, -1, -1, true, c2c);
  if (moving) add(r, region, protocol, "ccr-moving", "ccrm-50-kph-target-20", 50, 20, -1, -1, true, c2c);
  if (braking) {
    add(r, region, protocol, "ccr-braking", "ccrb-50-kph-40-m-2-ms2", 50, 50, 40, 2, true, c2c);
    add(r, region, protocol, "ccr-braking-close", "ccrb-50-kph-12-m-6-ms2", 50, 50, 12, 6, true, c2c);
  }
  if (vru) {
    add(r, region, protocol, "ped-far", "cpfa-ped-8-kph-ego-40", 40, 8, -1, -1, true, v);
    add(r, region, protocol, "ped-near", "cpna-ped-5-kph-ego-40", 40, 5, -1, -1, true, v);
    add(r, region, protocol, "ped-child-obstructed", "cpnco-child-5-kph-ego-40", 40, 5, -1, -1, true, v);
    add(r, region, protocol, "ped-longitudinal", "cpla-ped-5-kph-ego-40", 40, 5, -1, -1, true, v);
    add(r, region, protocol, "cyc-far", "cbfa-cyclist-20-kph-ego-50", 50, 20, -1, -1, true, v);
    add(r, region, protocol, "cyc-near", "cbna-cyclist-15-kph-ego-50", 50, 15, -1, -1, true, v);
    add(r, region, protocol, "cyc-longitudinal", "cbla-cyclist-10-kph-ego-40", 40, 10, -1, -1, true, v);
  }
  if (lane) add(r, region, protocol, "lane-keep", "lka-72-kph-drift-0-4-ms", 72, -1, -1, -1, true, l, 1.15, 0.0);
}

const QList<Row> &rows()
{
  static const QList<Row> k = [] {
    QList<Row> r;
    const QString fmvss127 = "49 CFR 571.127 (FMVSS 127) S7-S8";
    // Euro NCAP, ANCAP, Latin NCAP
    addEuroFamily(r, "euro-ncap", "AEB Car-to-Car Rear (CCR)", true, true, true, false, false, "Euro NCAP");
    add(r, "euro-ncap", "AEB Car-to-Car Front Turn-Across-Path (FTAP)", "ftap", "ftap-ego-15-oncoming-45", 15, 45, -1, -1, true,
        "Euro NCAP AEB Car-to-Car protocol v4.3.1 (ego 10, 15 or 20 km/h turning across an oncoming car at 30, 45 or 60 km/h)");
    {
      QList<Row> t;
      addEuroFamily(t, "euro-ncap", "AEB Vulnerable Road User (VRU) - Pedestrian", false, false, false, true, false, "Euro NCAP");
      for (const Row &x : t) if (x.scenario.startsWith("ped-")) r.append(x);
      t.clear();
      addEuroFamily(t, "euro-ncap", "AEB VRU - Cyclist", false, false, false, true, false, "Euro NCAP");
      for (const Row &x : t) if (x.scenario.startsWith("cyc-")) { Row y = x; y.protocol = "AEB VRU - Cyclist"; r.append(y); }
    }
    add(r, "euro-ncap", "AEB VRU - Powered Two-Wheeler", "ptw-stationary", "cmrs-50-kph", 50, -1, -1, -1, true,
        "Euro NCAP AEB/LSS VRU protocol v4.5.1 (CMRs 10-60 km/h in 5 km/h steps)");
    addEuroFamily(r, "euro-ncap", "Lane Support Systems (LSS) - LKA / LDW / ELK", false, false, false, false, true, "Euro NCAP");

    {
      QList<Row> t;
      addEuroFamily(t, "ancap", "Safety Assist", true, true, true, true, true, "ANCAP (follows Euro NCAP)");
      r.append(t);
    }
    {
      QList<Row> t;
      addEuroFamily(t, "latin-ncap", "Safety Assist - AEB / LSS", true, true, false, true, true, "Latin NCAP (follows Euro NCAP; CCRs and CCRb scored at 50 km/h)");
      for (const Row &x : t) if (x.scenario != "ped-child-obstructed" && x.scenario != "ped-longitudinal" && !x.scenario.startsWith("cyc-")) r.append(x);
    }

    // UNECE
    const QString r152 = "UN R152 (AEBS) Amendment 2";
    add(r, "unece", "R152 - Advanced Emergency Braking System (AEBS), M1/N1", "ccr-stationary", "r152-stationary-60-kph", 60, -1, -1, -1, true, r152 + ": stationary target, subject 20, 40 and 60 km/h");
    add(r, "unece", "R152 - Advanced Emergency Braking System (AEBS), M1/N1", "ccr-moving", "r152-moving-60-kph-target-20", 60, 20, -1, -1, true, r152 + ": target 20 km/h, subject 30 and 60 km/h");
    add(r, "unece", "R152 - Advanced Emergency Braking System (AEBS), M1/N1", "ccr-braking", "r152-ccrb-style-50-kph", 50, 50, 40, 2, false, "Studio's representative values (R152 has no decelerating-lead test)");
    add(r, "unece", "R152 - Advanced Emergency Braking System (AEBS), M1/N1", "ped-far", "r152-pedestrian-5-kph-ego-40", 40, 5, -1, -1, true, r152 + ": pedestrian 5 km/h, subject 20, 40 and 60 km/h");
    const QString r157 = "UN R157 (ALKS) Amendment 4, Annex 5";
    add(r, "unece", "R157 - Automated Lane Keeping Systems (ALKS)", "ccr-braking-close", "r157-lead-brakes-6-ms2-60-kph", 60, 60, 12, 6, true, r157 + ": lead vehicle decelerates at 6 m/s2 or more until standstill");
    add(r, "unece", "R157 - Automated Lane Keeping Systems (ALKS)", "ped-near", "r157-pedestrian-5-kph-60-kph", 60, 5, -1, -1, true, r157 + ": pedestrian crosses at 5 km/h for ALKS speeds up to 60 km/h");
    add(r, "unece", "R157 - Automated Lane Keeping Systems (ALKS)", "cut-in", "r157-cut-in-lateral-move-visible-0-72-s", -1, -1, -1, 3.0, false, "UN R157: lateral movement visible at least 0.72 s before intrusion; the speeds and gaps are Studio's representative values");

    // NHTSA
    add(r, "nhtsa", "FMVSS-126 - Electronic Stability Control", "esc-sine-dwell", "sine-with-dwell-80-kph", 80, -1, -1, -1, true,
        "49 CFR 571.126 S5.2/S7.9: 80 km/h coasting, 0.7 Hz sine with 500 ms dwell, yaw rate at most 35% of peak after 1.0 s and 20% after 1.75 s (steering amplitude is Studio's representative value)");
    add(r, "nhtsa", "FMVSS-135 - Light Vehicle Brake Systems", "brake-stop-100", "service-brake-100-kph", 100, -1, -1, -1, true,
        "49 CFR 571.135 S7.5: 100 km/h, stopping distance at most 70 m");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ccr-stationary", "fmvss127-stopped-lead-40-kph", 40, -1, -1, -1, true, fmvss127 + ": stopped lead, subject 10-80 km/h");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ccr-stationary", "fmvss127-stopped-lead-80-kph", 80, -1, -1, -1, true, fmvss127 + ": stopped lead, subject 10-80 km/h");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ccr-moving", "fmvss127-slower-lead-60-kph-lead-20", 60, 20, -1, -1, true, fmvss127 + ": lead 20 km/h, subject 40-80 km/h");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ccr-braking", "fmvss127-braking-lead-50-kph-40-m-0-3-g", 50, 50, 40, 2.94, true, fmvss127 + ": both 50 km/h, headway 12-40 m, lead decelerates 0.3-0.5 g");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ccr-braking-close", "fmvss127-braking-lead-50-kph-12-m-0-5-g", 50, 50, 12, 4.9, true, fmvss127 + ": both 50 km/h, headway 12-40 m, lead decelerates 0.3-0.5 g");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ped-far", "fmvss127-ped-from-left-8-kph-ego-40", 40, 8, -1, -1, true, fmvss127 + " S8.3: adult from the left at 8 km/h, subject 10-60 km/h");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ped-near", "fmvss127-ped-from-right-5-kph-ego-40", 40, 5, -1, -1, true, fmvss127 + " S8.3: adult from the right at 5 km/h, subject 10-60 km/h");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ped-child-obstructed", "fmvss127-child-behind-parked-cars-5-kph-ego-40", 40, 5, -1, -1, true, fmvss127 + " S8.3.3: child at 5 km/h behind parked cars, subject 10-50 km/h");
    add(r, "nhtsa", "FMVSS-127 - Automatic Emergency Braking", "ped-longitudinal", "fmvss127-ped-along-path-5-kph-ego-50", 50, 5, -1, -1, true, fmvss127 + " S8.5: pedestrian walking along the path at 5 km/h, subject 10-65 km/h");
    const QString paeb = "NHTSA NCAP PAEB (operating range above 10 and below 73 km/h); crossing speeds follow FMVSS 127 S8";
    add(r, "nhtsa", "AEB - Pedestrian (NCAP 2024+)", "ped-far", "paeb-ped-8-kph-ego-50", 50, 8, -1, -1, false, paeb);
    add(r, "nhtsa", "AEB - Pedestrian (NCAP 2024+)", "ped-near", "paeb-ped-5-kph-ego-50", 50, 5, -1, -1, false, paeb);
    add(r, "nhtsa", "AEB - Pedestrian (NCAP 2024+)", "ped-longitudinal", "paeb-ped-5-kph-ego-50", 50, 5, -1, -1, false, paeb);
    add(r, "nhtsa", "NCAP - Forward Collision Warning (FCW)", "ccr-stationary", "fcw-40-kph", 40, -1, -1, -1, false, "NHTSA NCAP FCW speeds were not retrievable; Studio's representative values");
    add(r, "nhtsa", "NCAP - Crash Imminent Braking (CIB)", "ccr-stationary", "cib-40-kph", 40, -1, -1, -1, false, "NHTSA NCAP CIB speeds were not retrievable; Studio's representative values");

    // IIHS
    const QString iihs = "IIHS Front Crash Prevention vehicle-to-vehicle (original protocol): stopped passenger car at 20 and 40 km/h";
    add(r, "iihs", "Front Crash Prevention - Vehicle-to-Vehicle", "ccr-stationary", "fcp-v2v-20-kph", 20, -1, -1, -1, true, iihs);
    add(r, "iihs", "Front Crash Prevention - Vehicle-to-Vehicle", "ccr-stationary", "fcp-v2v-40-kph", 40, -1, -1, -1, true, iihs);
    add(r, "iihs", "Headlights", "night-drive", "night-low-beams", -1, -1, -1, -1, false, "IIHS measures headlight illumination on a track; this is a visual night drive with low beams");

    // C-NCAP (2024 VRU values from a secondary summary of the appendix)
    const QString cn = "C-NCAP 2024 VRU appendix, as summarised by Xinhua (secondary source)";
    add(r, "c-ncap", "Active Safety - AEB", "ped-far", "cpfao-ped-6-5-kph-ego-40", 40, 6.5, -1, -1, true, cn);
    add(r, "c-ncap", "Active Safety - AEB", "ped-child-obstructed", "cpnco-child-5-kph-ego-40", 40, 5, -1, -1, true, cn);
    add(r, "c-ncap", "Active Safety - AEB", "ped-longitudinal", "cpla-ped-5-kph-ego-40", 40, 5, -1, -1, true, cn);
    add(r, "c-ncap", "Active Safety - AEB", "cyc-near", "cbnao-ebike-15-kph-ego-40", 40, 15, -1, -1, true, cn);
    add(r, "c-ncap", "Active Safety - AEB", "cyc-longitudinal", "cbla-ebike-15-kph-ego-40", 40, 15, -1, -1, true, cn);

    // JNCAP
    const QString jn = "JNCAP preventive safety test method (MLIT/NASVA)";
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ccr-stationary", "aeb-stationary-20-kph", 20, -1, -1, -1, true, jn + ": ego 10-60 km/h in 5 km/h steps");
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ccr-stationary", "aeb-stationary-60-kph", 60, -1, -1, -1, true, jn + ": ego 10-60 km/h in 5 km/h steps");
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ccr-moving", "aeb-moving-40-kph-target-20", 40, 20, -1, -1, true, jn + " (target 20 km/h per other documents)");
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ped-near", "aeb-ped-5-kph-ego-40", 40, 5, -1, -1, true, jn + ": adult at 5 km/h, 50% overlap, ego 10-60 km/h");
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ped-far", "aeb-ped-8-kph-ego-40", 40, 8, -1, -1, true, jn + ": extra case, adult at 8 km/h");
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ped-child-obstructed", "aeb-ped-obstructed-ego-40", 40, 5, -1, -1, true, jn + ": pedestrian behind an obstruction, ego 25-45 km/h");
    add(r, "jncap", "Preventive Safety - AEB (Vehicle / Pedestrian)", "ftap", "junction-ego-15-oncoming-40", 15, 40, -1, -1, true, jn + ": junction test, ego 10, 15 or 20 km/h turning across an oncoming car at 30-60 km/h (mirrored for right-hand traffic)");
    add(r, "jncap", "Preventive Safety - Lane Departure Prevention", "lane-keep", "ldp-60-kph", 60, -1, -1, -1, false, jn + ": test speed 60 km/h; drift speed is Studio's representative value", 1.5, 0.0);
    add(r, "jncap", "Pedal Misapplication Acceleration Control", "pedal-misapplication", "start-1-m-from-obstacle", -1, -1, 5.8, -1, true, jn + ": ego starts 1.0 m from the target and the accelerator is floored (5.8 m between centres)");

    // KNCAP
    const QString kn = "KNCAP as tabulated in a 2021 Korean paper (secondary source)";
    add(r, "kncap", "Active Safety - AEB / LKAS", "ccr-stationary", "aeb-stationary-50-kph", 50, -1, -1, -1, true, kn + ": AEB ego 10-50 km/h");
    add(r, "kncap", "Active Safety - AEB / LKAS", "ccr-moving", "aeb-moving-50-kph-target-20", 50, 20, -1, -1, true, kn + ": CCRm ego 30-70 km/h");
    add(r, "kncap", "Active Safety - AEB / LKAS", "lane-keep", "lkas-65-kph-drift-0-45-ms", 65, -1, -1, -1, true, kn + ": LDW/LKAS 65 km/h, lateral speed 0.1-0.8 m/s", 1.43, 0.0);

    // ASEAN NCAP
    const QString as = "ASEAN NCAP 2021-2025 protocol";
    add(r, "asean-ncap", "Safety Assist", "ccr-stationary", "aeb-city-40-kph", 40, -1, -1, -1, true, as + ": AEB City, ego 10-60 km/h");
    add(r, "asean-ncap", "Safety Assist", "ccr-moving", "aeb-inter-urban-50-kph-target-20", 50, 20, -1, -1, true, as + ": AEB Inter-Urban, ego 30-60 km/h, target 20 km/h");

    // Bharat NCAP
    add(r, "bharat-ncap", "Safety Assist Technologies", "esc-sine-dwell", "esc-test-80-kph", 80, -1, -1, -1, true,
        "Bharat NCAP AIS-197 requires an ESC test to UN GTR 8 or UN R140 (sine with dwell, as in FMVSS 126)");
    return r;
  }();
  return k;
}

QString slugOf(QString s)
{
  s = s.toLower();
  QString out;
  for (const QChar c : s) out += c.isLetterOrNumber() ? c : QChar('-');
  while (out.contains("--")) out.replace("--", "-");
  while (out.startsWith('-')) out.remove(0, 1);
  while (out.endsWith('-')) out.chop(1);
  return out;
}

const char *sourceFor(const QString &region)
{
  if (region == "latin-ncap" || region == "ancap" || region == "bharat-ncap")
    return "Follows the Euro NCAP protocols (by reference); Studio's representative values";
  if (region == "c-ncap") return "C-NCAP speed tables not retrievable; Studio's representative values";
  return "Studio's representative values";
}

}  // namespace

QString Variant::signature() const
{
  return QString("%1|%2|%3|%4|%5|%6|%7").arg(scenarioId).arg(egoKph).arg(targetKph).arg(gapM).arg(param).arg(yawDeg).arg(offsetM);
}

QList<Variant> variantsFor(const QString &regionId, const QString &protocolName)
{
  QList<Variant> out;
  const Demo d = demoFor(regionId, protocolName);
  for (const QString &sid : d.scenarioIds) {
    bool any = false;
    for (const Row &r : rows()) {
      if (regionId != r.region || protocolName != r.protocol || sid != r.scenario) continue;
      Variant v;
      v.regionId = regionId; v.protocol = protocolName; v.scenarioId = sid;
      v.label = r.label; v.egoKph = r.ego; v.targetKph = r.target; v.gapM = r.gap; v.param = r.param;
      v.yawDeg = r.yaw; v.offsetM = r.offset;
      v.published = r.published; v.source = r.source;
      v.id = regionId + "/" + slugOf(protocolName) + "/" + sid + "-" + r.label;
      out.append(v);
      any = true;
    }
    if (!any) {
      Variant v;
      v.regionId = regionId; v.protocol = protocolName; v.scenarioId = sid;
      v.label = "default"; v.published = false; v.source = sourceFor(regionId);
      v.id = regionId + "/" + slugOf(protocolName) + "/" + sid;
      out.append(v);
    }
  }
  return out;
}

QList<Variant> allVariants()
{
  QList<Variant> out;
  for (const auto &region : studio::testplans::regions())
    for (const auto &p : region.protocols) out << variantsFor(region.id, p.name);
  return out;
}

const Variant *variantById(const QString &id)
{
  static const QList<Variant> all = allVariants();
  for (const Variant &v : all) if (v.id == id) return &v;
  return nullptr;
}

Scenario applyVariant(const Scenario &base, const Variant &v)
{
  Scenario s = base;
  if (v.egoKph > 0) s.egoKph = v.egoKph;
  if (v.yawDeg > -999) s.startYawDeg = v.yawDeg;
  if (v.offsetM > -999) s.startOffsetM = v.offsetM;
  if (!s.actors.isEmpty()) {
    ActorSpec &a = s.actors[0];
    if (v.targetKph >= 0) a.speedKph = v.targetKph;
    if (v.gapM > 0) {
      a.aheadM = v.gapM;
      if (!s.route && !s.junction) s.straightM = std::max(s.straightM, v.gapM + 150.0);
    }
    if (v.param > 0) a.param = v.param;
  }
  return s;
}

}  // namespace studio::testplans::adas
