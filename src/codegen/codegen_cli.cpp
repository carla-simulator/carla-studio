// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// carla-studio codegen: the code-generation templates from the command line.
//   codegen templates --out DIR                                  copy the templates to edit
//   codegen sensor-rig --rig rig.json --out DIR [--templates DIR]
//   codegen dbc FILE.dbc --out DIR [--name BASE] [--templates DIR]

#include "codegen/codegen.h"

#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QStringList>

#include <cstdio>

namespace {

int usage() {
  std::fprintf(stderr,
    "carla-studio codegen - generate code from editable templates\n\n"
    "  carla-studio codegen templates --out DIR\n"
    "      copy the built-in templates to DIR to edit them (existing files are kept)\n"
    "  carla-studio codegen sensor-rig --rig rig.json --out DIR [--templates DIR]\n"
    "      the sensor rig as a CARLA Python script, a C++ LibCarla program and a\n"
    "      carla_ros_bridge objects.json (Studio writes rig.json with Generate code)\n"
    "  carla-studio codegen dbc FILE.dbc --out DIR [--name BASE] [--templates DIR]\n"
    "      C pack / unpack functions for every message and signal in a DBC file\n\n"
    "  --templates DIR   use the templates in DIR (from 'codegen templates') where present\n");
  return 2;
}

QString option(const QStringList &args, const QString &name) {
  const qsizetype i = args.indexOf(name);
  return (i >= 0 && i + 1 < args.size()) ? args.at(i + 1) : QString();
}

int report(bool ok, const QStringList &written, const QString &error) {
  if (!ok) {
    std::fprintf(stderr, "codegen: %s\n", qPrintable(error));
    return 1;
  }
  for (const QString &f : written) std::printf("%s\n", qPrintable(f));
  return 0;
}

}  // namespace

int carla_cli_codegen_main(int argc, char **argv) {
  QStringList args;
  for (int i = 1; i < argc; ++i) args << QString::fromLocal8Bit(argv[i]);
  if (args.isEmpty() || args.contains("--help") || args.contains("-h")) return usage();
  const QString what = args.first();
  const QString out = option(args, "--out");
  const QString templates = option(args, "--templates");
  if (out.isEmpty()) return usage();

  using namespace studio::codegen;
  QStringList written;
  QString error;
  if (what == "templates") {
    const bool ok = exportTemplates(out, &written, &error);
    return report(ok, written, error);
  }
  if (what == "sensor-rig") {
    const QString rigPath = option(args, "--rig");
    if (rigPath.isEmpty()) return usage();
    QFile f(rigPath);
    if (!f.open(QIODevice::ReadOnly)) return report(false, {}, "cannot read " + rigPath);
    Rig rig;
    if (!rigFromJson(QJsonDocument::fromJson(f.readAll()).object(), &rig, &error)) return report(false, {}, error);
    const auto files = generate("sensor_rig", rigContext(rig), templates, &error);
    const bool ok = !files.isEmpty() && writeFiles(files, out, &written, &error);
    return report(ok, written, error);
  }
  if (what == "dbc") {
    if (args.size() < 2 || args.at(1).startsWith("--")) return usage();
    const QString dbcPath = args.at(1);
    QFile f(dbcPath);
    if (!f.open(QIODevice::ReadOnly)) return report(false, {}, "cannot read " + dbcPath);
    Dbc dbc;
    if (!parseDbc(QString::fromLatin1(f.readAll()), &dbc, &error)) return report(false, {}, dbcPath + ": " + error);
    const QString base = option(args, "--name").isEmpty() ? QFileInfo(dbcPath).completeBaseName() : option(args, "--name");
    const auto files = generate("dbc_codec", dbcContext(dbc, base, QFileInfo(dbcPath).fileName()), templates, &error);
    const bool ok = !files.isEmpty() && writeFiles(files, out, &written, &error);
    return report(ok, written, error);
  }
  return usage();
}
