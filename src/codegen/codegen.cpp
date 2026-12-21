// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "codegen/codegen.h"

#include "codegen/template_engine.h"
#include "codegen/templates_embedded.h"

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QRegularExpression>
#include <QSet>
#include <QVariantList>

namespace studio::codegen {

namespace {

// A number for generated source: shortest exact form, with a decimal point so C, C++ and Python
// all read it as a floating-point value.
QString floatLiteral(double v) {
  QString s = QString::number(v, 'g', 15);
  if (!s.contains(QLatin1Char('.')) && !s.contains(QLatin1Char('e')) && !s.contains(QLatin1String("inf"))
      && !s.contains(QLatin1String("nan")))
    s += QStringLiteral(".0");
  return s;
}

}  // namespace

QString identifier(const QString &name) {
  QString out;
  bool lastUnderscore = false;
  for (const QChar c : name) {
    if (c.isLetterOrNumber() && c.unicode() < 128) {
      out += c.toLower();
      lastUnderscore = false;
    } else if (!lastUnderscore && !out.isEmpty()) {
      out += QLatin1Char('_');
      lastUnderscore = true;
    }
  }
  while (out.endsWith(QLatin1Char('_'))) out.chop(1);
  if (out.isEmpty()) out = QStringLiteral("item");
  if (out.at(0).isDigit()) out.prepend(QLatin1Char('_'));
  return out;
}

// ---- sensor rig -------------------------------------------------------------------------------

QJsonObject rigToJson(const Rig &rig) {
  QJsonObject root;
  root.insert("version", 1);
  root.insert("vehicle", rig.vehicle);
  root.insert("host", rig.host);
  root.insert("port", rig.port);
  QJsonArray sensors;
  for (const RigSensor &s : rig.sensors) {
    QJsonObject e;
    e.insert("id", s.id);
    e.insert("sense", s.sense);
    e.insert("blueprint", s.blueprint);
    e.insert("transform", QJsonObject{{"x", s.x}, {"y", s.y}, {"z", s.z},
                                      {"roll", s.roll}, {"pitch", s.pitch}, {"yaw", s.yaw}});
    QJsonObject attrs;
    for (const auto &a : s.attributes) attrs.insert(a.first, a.second);
    e.insert("attributes", attrs);
    sensors.append(e);
  }
  root.insert("sensors", sensors);
  return root;
}

bool rigFromJson(const QJsonObject &json, Rig *rig, QString *error) {
  if (json.value("version").toInt() != 1) {
    if (error) *error = QStringLiteral("rig.json: unsupported or missing \"version\" (expected 1)");
    return false;
  }
  Rig r;
  r.vehicle = json.value("vehicle").toString(r.vehicle);
  r.host = json.value("host").toString(r.host);
  r.port = json.value("port").toInt(r.port);
  QSet<QString> ids;
  for (const QJsonValue &v : json.value("sensors").toArray()) {
    const QJsonObject e = v.toObject();
    RigSensor s;
    s.id = e.value("id").toString();
    s.sense = e.value("sense").toString();
    s.blueprint = e.value("blueprint").toString();
    if (s.id.isEmpty() || s.blueprint.isEmpty()) {
      if (error) *error = QStringLiteral("rig.json: every sensor needs an \"id\" and a \"blueprint\"");
      return false;
    }
    if (ids.contains(s.id)) {
      if (error) *error = QStringLiteral("rig.json: sensor id \"%1\" appears twice").arg(s.id);
      return false;
    }
    ids.insert(s.id);
    const QJsonObject t = e.value("transform").toObject();
    s.x = t.value("x").toDouble(); s.y = t.value("y").toDouble(); s.z = t.value("z").toDouble();
    s.roll = t.value("roll").toDouble(); s.pitch = t.value("pitch").toDouble(); s.yaw = t.value("yaw").toDouble();
    const QJsonObject attrs = e.value("attributes").toObject();
    for (auto it = attrs.begin(); it != attrs.end(); ++it) {
      const QJsonValue av = it.value();
      s.attributes.append({it.key(), av.isString() ? av.toString()
                                     : av.isBool() ? QString(av.toBool() ? "true" : "false")
                                     : QString::number(av.toDouble(), 'g', 15)});
    }
    r.sensors.append(s);
  }
  *rig = r;
  return true;
}

QVariantMap rigContext(const Rig &rig) {
  QVariantList sensors;
  for (const RigSensor &s : rig.sensors) {
    QVariantList attrs;
    for (const auto &a : s.attributes)
      attrs.append(QVariantMap{{"key", a.first}, {"value", a.second}});
    sensors.append(QVariantMap{
      {"id", s.id}, {"var", identifier(s.id)}, {"sense", s.sense}, {"blueprint", s.blueprint},
      {"x", floatLiteral(s.x)}, {"y", floatLiteral(s.y)}, {"z", floatLiteral(s.z)},
      {"roll", floatLiteral(s.roll)}, {"pitch", floatLiteral(s.pitch)}, {"yaw", floatLiteral(s.yaw)},
      // carla_ros_bridge spawn points are in ROS axes: y, pitch and yaw change sign.
      {"ros_y", floatLiteral(-s.y)}, {"ros_pitch", floatLiteral(-s.pitch)}, {"ros_yaw", floatLiteral(-s.yaw)},
      {"attributes", attrs},
      {"is_camera", s.blueprint.startsWith(QLatin1String("sensor.camera."))},
    });
  }
  return QVariantMap{
    {"generator", QStringLiteral("CARLA Studio")},
    {"vehicle", rig.vehicle}, {"host", rig.host}, {"port", rig.port},
    {"sensor_count", static_cast<int>(rig.sensors.size())},
    {"sensors", sensors},
  };
}

// ---- DBC --------------------------------------------------------------------------------------

bool parseDbc(const QString &text, Dbc *dbc, QString *error) {
  static const QRegularExpression boRe(QStringLiteral(R"re(^\s*BO_\s+(\d+)\s+(\w+)\s*:\s*(\d+)\s+(\w+))re"));
  static const QRegularExpression sgRe(QStringLiteral(
    R"re(^\s*SG_\s+(\w+)\s*(M|m\d+)?\s*:\s*(\d+)\|(\d+)@([01])([+-])\s*\(\s*([^,]+?)\s*,\s*([^)]+?)\s*\)\s*\[\s*([^|]*?)\s*\|\s*([^\]]*?)\s*\]\s*"([^"]*)")re"));
  Dbc out;
  const QStringList lines = text.split(QRegularExpression(QStringLiteral("\r?\n")));
  for (qsizetype n = 0; n < lines.size(); ++n) {
    const QString &line = lines.at(n);
    if (const auto m = boRe.match(line); m.hasMatch()) {
      DbcMessage msg;
      const quint64 rawId = m.captured(1).toULongLong();
      msg.extended = (rawId & 0x80000000ULL) != 0;
      msg.id = static_cast<quint32>(rawId & 0x1FFFFFFFULL);
      msg.name = m.captured(2);
      msg.dlc = m.captured(3).toInt();
      msg.sender = m.captured(4);
      if (msg.dlc < 0 || msg.dlc > 64) {
        if (error) *error = QStringLiteral("line %1: message %2 has a DLC of %3 bytes").arg(n + 1).arg(msg.name).arg(msg.dlc);
        return false;
      }
      out.messages.append(msg);
      continue;
    }
    if (const auto m = sgRe.match(line); m.hasMatch()) {
      if (out.messages.isEmpty()) {
        if (error) *error = QStringLiteral("line %1: signal %2 comes before any message").arg(n + 1).arg(m.captured(1));
        return false;
      }
      DbcSignal s;
      s.name = m.captured(1);
      s.mux = m.captured(2);
      s.start = m.captured(3).toInt();
      s.length = m.captured(4).toInt();
      s.intel = m.captured(5) == QLatin1String("1");
      s.isSigned = m.captured(6) == QLatin1String("-");
      s.factor = m.captured(7).toDouble();
      s.offset = m.captured(8).toDouble();
      s.min = m.captured(9).toDouble();
      s.max = m.captured(10).toDouble();
      s.unit = m.captured(11);
      DbcMessage &msg = out.messages.last();
      if (s.length < 1 || s.length > 64 || s.factor == 0.0) {
        if (error) *error = QStringLiteral("line %1: signal %2 has length %3 or factor %4")
                              .arg(n + 1).arg(s.name).arg(s.length).arg(s.factor);
        return false;
      }
      // Every bit of the signal must be inside the message.
      int pos = s.start;
      for (int k = 0; k < s.length; ++k) {
        if (pos < 0 || pos >= msg.dlc * 8) {
          if (error) *error = QStringLiteral("line %1: signal %2 does not fit in the %3 bytes of %4")
                                .arg(n + 1).arg(s.name).arg(msg.dlc).arg(msg.name);
          return false;
        }
        if (s.intel) ++pos;
        else pos = (pos % 8 == 0) ? pos + 15 : pos - 1;
      }
      msg.sigs.append(s);
    }
  }
  if (out.messages.isEmpty()) {
    if (error) *error = QStringLiteral("no BO_ messages found");
    return false;
  }
  *dbc = out;
  return true;
}

QVariantMap dbcContext(const Dbc &dbc, const QString &base, const QString &sourceName) {
  const QString b = identifier(base);
  QVariantList messages;
  for (const DbcMessage &m : dbc.messages) {
    QVariantList sigs;
    for (const DbcSignal &s : m.sigs) {
      sigs.append(QVariantMap{
        {"name", s.name}, {"cname", identifier(s.name)},
        {"start", s.start}, {"length", s.length},
        {"intel", s.intel ? 1 : 0}, {"is_intel", s.intel},
        {"signed", s.isSigned ? 1 : 0}, {"is_signed", s.isSigned},
        {"factor", floatLiteral(s.factor)}, {"offset", floatLiteral(s.offset)},
        {"min", floatLiteral(s.min)}, {"max", floatLiteral(s.max)},
        {"has_range", s.max > s.min},
        {"unit", s.unit}, {"mux", s.mux},
      });
    }
    messages.append(QVariantMap{
      {"name", m.name}, {"cname", identifier(m.name)}, {"CNAME", identifier(m.name).toUpper()},
      {"id", static_cast<qulonglong>(m.id)},
      {"id_hex", QStringLiteral("0x%1").arg(m.id, m.extended ? 8 : 3, 16, QLatin1Char('0')).toUpper().replace("0X", "0x")},
      {"extended", m.extended}, {"dlc", m.dlc}, {"sender", m.sender},
      {"sigs", sigs}, {"signal_count", static_cast<int>(m.sigs.size())},
    });
  }
  return QVariantMap{
    {"generator", QStringLiteral("CARLA Studio")},
    {"base", b}, {"BASE", b.toUpper()}, {"source", sourceName},
    {"messages", messages},
  };
}

// ---- templates and output ---------------------------------------------------------------------

QStringList templateGroups() { return {QStringLiteral("sensor_rig"), QStringLiteral("dbc_codec")}; }

QList<GeneratedFile> generate(const QString &group, const QVariantMap &ctx, const QString &userTemplateDir,
                              QString *error) {
  // Built-in templates of the group, each replaced by the user's copy when there is one.
  QMap<QString, QString> templates;   // path inside the group -> template text
  const QString prefix = group + QLatin1Char('/');
  for (const EmbeddedTemplate &t : embeddedTemplates()) {
    const QString path = QString::fromUtf8(t.path);
    if (path.startsWith(prefix)) templates.insert(path.mid(prefix.size()), QString::fromUtf8(t.body));
  }
  if (!userTemplateDir.isEmpty()) {
    const QDir groupDir(QDir(userTemplateDir).filePath(group));
    if (groupDir.exists()) {
      QDirIterator it(groupDir.path(), QDir::Files, QDirIterator::Subdirectories);
      while (it.hasNext()) {
        const QString file = it.next();
        QFile f(file);
        if (f.open(QIODevice::ReadOnly)) templates.insert(groupDir.relativeFilePath(file), QString::fromUtf8(f.readAll()));
      }
    }
  }
  if (templates.isEmpty()) {
    if (error) *error = QStringLiteral("no templates for \"%1\"").arg(group);
    return {};
  }
  QList<GeneratedFile> out;
  for (auto it = templates.constBegin(); it != templates.constEnd(); ++it) {
    QString err;
    const QString name = renderTemplate(it.key(), ctx, &err);
    const QString body = err.isEmpty() ? renderTemplate(it.value(), ctx, &err) : QString();
    if (!err.isEmpty()) {
      if (error) *error = QStringLiteral("%1/%2: %3").arg(group, it.key(), err);
      return {};
    }
    out.append({name, body});
  }
  return out;
}

bool writeFiles(const QList<GeneratedFile> &files, const QString &outDir, QStringList *written, QString *error) {
  const QDir dir(outDir);
  for (const GeneratedFile &g : files) {
    const QString path = dir.filePath(g.path);
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
      if (error) *error = QStringLiteral("cannot write %1").arg(path);
      return false;
    }
    f.write(g.content.toUtf8());
    if (written) written->append(path);
  }
  return true;
}

bool exportTemplates(const QString &dirPath, QStringList *written, QString *error) {
  const QDir dir(dirPath);
  for (const EmbeddedTemplate &t : embeddedTemplates()) {
    const QString path = dir.filePath(QString::fromUtf8(t.path));
    if (QFileInfo::exists(path)) continue;   // the user's edits are kept
    QDir().mkpath(QFileInfo(path).absolutePath());
    QFile f(path);
    if (!f.open(QIODevice::WriteOnly)) {
      if (error) *error = QStringLiteral("cannot write %1").arg(path);
      return false;
    }
    f.write(t.body);
    if (written) written->append(path);
  }
  return true;
}

}  // namespace studio::codegen
