// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// The ADAS and active-safety scenarios behind the regional protocol catalogue (test_plans.h).
// Plain data, no simulator: the runner (adas_runner.h) turns a Scenario into actors in CARLA.
//
// Every protocol of every region is either mapped to scenarios here or listed with the reason it
// cannot be shown as a driving scenario (crash tests, impactor tests, lighting, driver monitoring).
// A test keeps that complete, so a protocol added to the catalogue has to be classified.

#pragma once

#include <QList>
#include <QString>
#include <QStringList>

namespace studio::testplans::adas {

enum class ActorKind { Car, Pedestrian, Child, Cyclist, Motorcycle };

enum class Motion {
  Parked,      // stands still (hand brake on)
  Constant,    // keeps speedKph along the lane
  BrakeAfter,  // keeps speedKph, then brakes at `param` m/s^2 from `startS` seconds until it stops
  CrossAtTtc,  // waits, then crosses to crossToM when the ego is `param` seconds from the crossing point
  CutIn,       // keeps speedKph in its lane, then moves over to the ego lane from `startS` seconds
  CutOut,      // in the ego lane at speedKph, then moves out of it from `startS` seconds
  AlongRoad,   // walks or rides along the lane at speedKph (in the ego direction)
  JunctionOncoming,  // at a junction, an oncoming car drives straight at speedKph (the L5 driver drives it); the ego turns left across it
};

// Scripted ego: the test drives the vehicle itself (a steering or pedal input) instead of the L5 driver.
enum class EgoScript {
  None,
  SineWithDwell,       // FMVSS 126 stability test: coast, then a sine-with-dwell steering input
  FullBrake,           // FMVSS 135 stopping-distance test: coast, then full service brake
  PedalMisapplication, // from rest with an obstacle ahead, the accelerator is floored
};

struct ActorSpec {
  ActorKind kind = ActorKind::Car;
  Motion    motion = Motion::Parked;
  double    aheadM = 0;      // along the lane from the ego start
  double    lateralM = 0;    // across the lane; positive is to the right of the lane centre
  double    speedKph = 0;
  double    param = 0;       // see Motion
  double    startS = 0;      // see Motion
  double    crossToM = 0;    // CrossAtTtc: lateral position it walks to
  bool      occluder = false; // only hides another actor (a parked car): left out of the closest-gap score
};

struct Scenario {
  QString id;
  QString title;
  QString summary;
  double  egoKph = 50;       // speed the ego starts at (and the L5 driver is asked to hold)
  double  straightM = 220;   // straight lane needed ahead of the ego start
  double  durationS = 30;    // longest a run lasts
  bool    route = false;     // drive a route to a far destination instead of a straight stretch
  EgoScript script = EgoScript::None;
  double  startOffsetM = 0;  // the ego starts this far right of the lane centre ...
  double  startYawDeg = 0;   // ... and turned this many degrees to the right (lane-keeping recovery)
  bool    night = false;     // played at night with the headlights on
  bool    junction = false;  // played at a junction where the ego turns left: straightM is its approach, the actor's aheadM the oncoming car's
  QList<ActorSpec> actors;
};

// All scenarios, in a stable order.
const QList<Scenario> &scenarios();
const Scenario *scenario(const QString &id);

// One run of a scenario with the parameters of one standard. Every runnable catalogue entry has one per
// scenario it plays; where the standard publishes its values they are used and `published` is set, otherwise
// they are Studio's representative values and `source` says what they follow.
struct Variant {
  QString id;            // "<region>/<protocol-slug>/<scenario>[-<ego kph>]", unique
  QString regionId;
  QString protocol;
  QString scenarioId;
  QString label;         // what the video shows, for the file name
  double  egoKph = -1;   // overrides, -1 keeps the scenario's own
  double  targetKph = -1;
  double  gapM = -1;
  double  param = -1;    // lead deceleration (m/s2) or crossing trigger (s) of the first actor
  double  yawDeg = -1000;    // lane keeping: heading error at the start (a lateral drift speed); -1000 keeps the scenario's
  double  offsetM = -1000;   // lane keeping: start offset from the lane centre
  bool    published = false;
  QString source;
  // Two variants with the same signature are the same run; the batch recorder plays it once.
  QString signature() const;
};
QList<Variant> variantsFor(const QString &regionId, const QString &protocolName);
QList<Variant> allVariants();
const Variant *variantById(const QString &id);
Scenario applyVariant(const Scenario &base, const Variant &v);

// What a protocol of the catalogue shows: scenario ids, or empty with the reason there is none.
struct Demo {
  QStringList scenarioIds;
  QString     reason;
  bool        runnable() const { return !scenarioIds.isEmpty(); }
};
Demo demoFor(const QString &regionId, const QString &protocolName);

}  // namespace studio::testplans::adas
