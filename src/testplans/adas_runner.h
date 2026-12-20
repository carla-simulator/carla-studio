// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Plays an ADAS scenario (adas_scenarios.h) in a running simulator through libCARLA and scores it.
// The ego is Studio's default vehicle. Either the SAE L5 driver (libCARLA's BehaviorAgent, the one
// behind the L5 button) drives it, or, with `manual`, nobody does: the run waits while you drive the
// hero vehicle with your own controller. Both are scored the same way.

#pragma once

#include <QString>

#include <functional>

#include "testplans/adas_scenarios.h"

namespace studio::testplans::adas {

struct RunOptions {
  QString host = "localhost";
  int     port = 2000;
  QString map;            // empty keeps the loaded map
  QString vehicle;        // blueprint id; empty uses Studio's configured vehicle
  bool    manual = false; // you drive; the L5 driver stays off
  QString recordDir;      // when set, the run is recorded under <recordDir> (kept on this computer)
  QString recordFolder;   // folder below recordDir, for example "euro-ncap/aeb-car-to-car-rear-ccr"; empty groups by kind
  QString recordName;     // start of the file name, for example "ccr-stationary_ccrs-50-kph"; empty derives it
  QString variantNote;    // written into the run's .json: which standard's values these are, and their source
  std::function<void()> onEgoReady;   // manual mode: called on the runner's thread once the hero exists
  // Both modes: called on the runner's thread with the hero's actor id once it is spawned, so the
  // caller can show it (a headless simulator has no window following it).
  std::function<void(unsigned actorId)> onEgoSpawned;
  std::function<void(const QString &)> log;
  std::function<bool()> cancelled;
};

struct RunResult {
  bool    ran = false;       // the scenario was set up and played
  bool    pass = false;
  bool    collided = false;
  double  impactKph = 0;
  double  minGapM = -1;      // closest approach to any target; -1 if there was none
  double  maxLaneDevM = 0;   // furthest from the lane centre (route scenarios)
  double  maxOverLimitKph = 0;
  double  settledDevM = 0;   // lane-keeping: furthest from the centre after the first 12 s
  double  stopDistM = -1;    // braking test: distance from brake application to standstill
  double  yawRatio1 = -1;    // stability test: yaw rate 1.0 s after the steering ends, as a share of the peak
  double  yawRatio2 = -1;    // ... and 1.75 s after
  double  durationS = 0;
  QString verdict;
  QString error;             // why it could not run
};

// True when this Studio was built with libCARLA (and, for the L5 driver, its navigation agents).
bool runnerAvailable();
bool l5DriverAvailable();

RunResult runScenario(const Scenario &scenario, const RunOptions &options);

// Where recordings go unless told otherwise: the user's Movies folder, outside any repository.
QString defaultVideoDir();

// Folder below the video directory for one protocol of the catalogue: "<region id>/<protocol name as a slug>".
QString videoFolderFor(const QString &regionId, const QString &protocolName);

// File-name start for a variant's video: "<scenario id>_<variant label, or the scenario title when default>".
QString videoNameFor(const Scenario &scenario, const QString &variantLabel);

// Rewrites <dir>/index.md: every region and protocol, the scenarios it plays, and the videos found.
void writeVideoIndex(const QString &dir);

}  // namespace studio::testplans::adas
