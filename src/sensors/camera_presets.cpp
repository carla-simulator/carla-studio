// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "sensors/camera_presets.h"

#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>

#include <algorithm>

namespace studio::sensors
{

namespace
{

std::optional<double> optNumber(const QJsonValue &v)
{
  if (v.isDouble()) return v.toDouble();
  return std::nullopt;
}

CameraPreset parsePreset(const QJsonObject &o)
{
  CameraPreset p;
  p.id = o.value("id").toString();
  p.displayName = o.value("display_name").toString(p.id);
  p.sensorMaker = o.value("sensor_maker").toString();
  p.sensorPart = o.value("sensor_part").toString();
  p.opticalFormat = o.value("optical_format").toString();
  const QJsonArray px = o.value("active_px").toArray();
  if (px.size() == 2) {
    p.activeWidth = px.at(0).toInt();
    p.activeHeight = px.at(1).toInt();
  }
  p.pixelUm = optNumber(o.value("pixel_um"));
  p.shutter = o.value("shutter").toString();
  p.chroma = o.value("chroma").toString();
  p.hdrDb = optNumber(o.value("hdr_db"));
  if (o.value("lfm").isBool()) p.lfm = o.value("lfm").toBool();
  for (const QJsonValue &mv : o.value("fps_modes").toArray()) {
    const QJsonObject m = mv.toObject();
    FpsMode mode;
    mode.width = m.value("w").toInt();
    mode.height = m.value("h").toInt();
    mode.fps = m.value("fps").toDouble();
    if (mode.fps > 0.0) p.fpsModes.append(mode);
  }
  p.interface = o.value("interface").toString();
  for (const QJsonValue &lv : o.value("lens_options").toArray()) {
    const QJsonObject l = lv.toObject();
    LensOption lens;
    lens.label = l.value("label").toString();
    lens.hfov = optNumber(l.value("hfov"));
    lens.vfov = optNumber(l.value("vfov"));
    lens.dfov = optNumber(l.value("dfov"));
    p.lensOptions.append(lens);
  }
  p.sourceUrl = o.value("source_url").toString();
  p.notes = o.value("notes").toString();
  return p;
}

}  // namespace

QStringList builtinProfileNames()
{
  return {"AutomotiveHDR", "AutomotiveHDRClean", "WideHDR8MP", "LegacyCCD",
          "LogHDR",        "Smartphone",         "Cinematic",  "GoPro",
          "Dashcam"};
}

QList<CameraPreset> parseCatalog(const QByteArray &json, QString *error)
{
  QJsonParseError perr;
  const QJsonDocument doc = QJsonDocument::fromJson(json, &perr);
  if (doc.isNull() || !doc.isObject()) {
    if (error) *error = perr.errorString();
    return {};
  }
  QList<CameraPreset> out;
  for (const QJsonValue &v : doc.object().value("presets").toArray()) {
    CameraPreset p = parsePreset(v.toObject());
    if (p.id.isEmpty() || p.activeWidth <= 0 || p.activeHeight <= 0) continue;
    const bool dup = std::any_of(out.begin(), out.end(),
      [&](const CameraPreset &q) { return q.id == p.id; });
    if (!dup) out.append(p);
  }
  return out;
}

CarlaCameraAttrs toCarlaAttrs(const CameraPreset &preset, int lensIndex, int fpsIndex,
                              const QString &postProcessProfile)
{
  CarlaCameraAttrs a;
  a.imageSizeX = preset.activeWidth;
  a.imageSizeY = preset.activeHeight;
  a.postProcessProfile = postProcessProfile;

  if (fpsIndex >= 0 && fpsIndex < preset.fpsModes.size()) {
    const FpsMode &m = preset.fpsModes.at(fpsIndex);
    if (m.width > 0 && m.height > 0) {
      a.imageSizeX = m.width;
      a.imageSizeY = m.height;
    }
    a.sensorTick = 1.0 / m.fps;
  }

  double hfov = 90.0;
  if (lensIndex >= 0 && lensIndex < preset.lensOptions.size()) {
    const LensOption &l = preset.lensOptions.at(lensIndex);
    if (l.hfov) hfov = *l.hfov;
  }
  a.fov = hfov;
  a.blueprintId = hfov > kMaxPinholeFovDeg ? QStringLiteral("sensor.camera.rgb_fisheye")
                                           : QStringLiteral("sensor.camera.rgb");
  if (a.blueprintId == QLatin1String("sensor.camera.rgb_fisheye")) a.fov = 90.0;
  return a;
}

}  // namespace studio::sensors
