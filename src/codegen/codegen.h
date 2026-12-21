// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// Code generation from editable templates. Two template groups ship with Studio:
//   sensor_rig  the sensor rig set up in Sense and Assembly, as a CARLA Python script, a C++
//               LibCarla program and a carla_ros_bridge objects.json
//   dbc_codec   C pack / unpack functions for the CAN messages and signals of a DBC file
// The templates are plain text files (src/codegen/templates, Apache-2.0) built into Studio.
// exportTemplates copies them to a folder; generate then takes any file found in that folder in
// place of the built-in one, and also renders extra files the user adds to a group's folder.

#pragma once

#include <QJsonObject>
#include <QList>
#include <QPair>
#include <QString>
#include <QStringList>
#include <QVariantMap>

namespace studio::codegen {

// ---- sensor rig -------------------------------------------------------------------------------

struct RigSensor {
  QString id;          // unique, e.g. "fisheye_front_1"
  QString sense;       // the Sense entry it came from, e.g. "Fisheye"
  QString blueprint;   // e.g. "sensor.camera.rgb"
  double x = 0, y = 0, z = 0;           // metres, CARLA actor frame (x forward, y right, z up)
  double roll = 0, pitch = 0, yaw = 0;  // degrees
  QList<QPair<QString, QString>> attributes;   // blueprint attribute name and value
};

struct Rig {
  QString vehicle = QStringLiteral("vehicle.lincoln.mkz_2017");
  QString host = QStringLiteral("localhost");
  int port = 2000;
  QList<RigSensor> sensors;
};

// rig.json, the file Studio writes next to the generated code and `carla-studio codegen
// sensor-rig --rig` reads back: {"version": 1, "vehicle", "host", "port", "sensors": [...]}.
QJsonObject rigToJson(const Rig &rig);
bool rigFromJson(const QJsonObject &json, Rig *rig, QString *error);
QVariantMap rigContext(const Rig &rig);

// ---- DBC --------------------------------------------------------------------------------------

struct DbcSignal {
  QString name;
  int start = 0;        // DBC start bit (LSB for Intel, MSB for Motorola)
  int length = 1;
  bool intel = true;    // @1 little endian (Intel), @0 big endian (Motorola)
  bool isSigned = false;
  double factor = 1, offset = 0, min = 0, max = 0;
  QString unit;
  QString mux;          // "M" for the multiplexer switch, "m<n>" for a multiplexed signal, else empty
};

struct DbcMessage {
  quint32 id = 0;       // without the extended-frame flag
  bool extended = false;
  QString name;
  int dlc = 8;
  QString sender;
  QList<DbcSignal> sigs;
};

struct Dbc { QList<DbcMessage> messages; };

// Reads BO_ and SG_ lines (the messages and signals); everything else is ignored.
bool parseDbc(const QString &text, Dbc *dbc, QString *error);
QVariantMap dbcContext(const Dbc &dbc, const QString &base, const QString &sourceName);

// ---- templates and output ---------------------------------------------------------------------

struct GeneratedFile { QString path; QString content; };

QStringList templateGroups();
// Renders every template of group with ctx. Template file names are rendered too, so
// "dbc_codec/{{base}}_codec.h" becomes "vehicle_codec.h". userTemplateDir may be empty.
QList<GeneratedFile> generate(const QString &group, const QVariantMap &ctx, const QString &userTemplateDir,
                              QString *error);
bool writeFiles(const QList<GeneratedFile> &files, const QString &outDir, QStringList *written, QString *error);
// Copies the built-in templates to dir (dir/sensor_rig/..., dir/dbc_codec/...), never
// overwriting a file that is already there.
bool exportTemplates(const QString &dir, QStringList *written, QString *error);

// A C / C++ / Python identifier made from any name: "Fisheye Front" -> "fisheye_front".
QString identifier(const QString &name);

}  // namespace studio::codegen
