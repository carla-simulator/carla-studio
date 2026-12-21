// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QByteArray>
#include <QList>
#include <QString>
#include <QStringList>

#include <optional>

// Camera preset catalogue. Two kinds of entries:
//   * CARLA post-process profiles (the nine JSON profiles that ship with
//     CARLA 1.0 content, selected with the `post_process_profile` blueprint
//     attribute on the RGB-family cameras),
//   * generic sensor-class presets built from datasheet facts (resolution,
//     frame rate, pixel size, shutter, dynamic range, lens field of view).
// Unknown datasheet values stay unset; nothing is invented.
namespace studio::sensors
{

struct FpsMode
{
  int width = 0;
  int height = 0;
  double fps = 0.0;
};

struct LensOption
{
  QString label;
  std::optional<double> hfov;
  std::optional<double> vfov;
  std::optional<double> dfov;
};

struct CameraPreset
{
  QString id;
  QString displayName;

  QString sensorMaker;
  QString sensorPart;
  QString opticalFormat;
  int activeWidth = 0;
  int activeHeight = 0;
  std::optional<double> pixelUm;
  QString shutter;  // "rolling" | "global"
  QString chroma;   // "rgb" | "mono" | "rgb-ir"
  std::optional<double> hdrDb;
  std::optional<bool> lfm;
  QList<FpsMode> fpsModes;
  QString interface;
  QList<LensOption> lensOptions;
  QString sourceUrl;
  QString notes;
};

// What a preset resolves to in CARLA blueprint attributes.
struct CarlaCameraAttrs
{
  QString blueprintId;  // sensor.camera.rgb or sensor.camera.rgb_fisheye
  int imageSizeX = 0;
  int imageSizeY = 0;
  double fov = 90.0;  // horizontal, degrees (pinhole only)
  double sensorTick = 0.0;  // seconds, 0 = every frame
  QString postProcessProfile;  // empty = server default
};

// The nine post-process profile names CARLA 1.0 content ships.
QStringList builtinProfileNames();

// Parses a catalogue document ({"schema":1,"presets":[...]}). Entries without
// an id or without a resolution are skipped; `error` (if given) is set only
// when the document itself cannot be parsed.
QList<CameraPreset> parseCatalog(const QByteArray &json, QString *error = nullptr);

// Pinhole fov beyond this is not representable; such lenses use the fisheye
// camera blueprint instead.
constexpr double kMaxPinholeFovDeg = 170.0;

// Resolves a preset plus the chosen lens option (index into lensOptions, -1
// for none) and frame-rate mode (index into fpsModes, -1 for none) to
// blueprint attributes.
CarlaCameraAttrs toCarlaAttrs(const CameraPreset &preset, int lensIndex, int fpsIndex,
                              const QString &postProcessProfile = QString());

}  // namespace studio::sensors
