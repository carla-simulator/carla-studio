// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "vehicle/import/mesh_geometry.h"

#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QTextStream>

#include <algorithm>
#include <cmath>

namespace carla_studio::vehicle_import {

namespace {

static const QRegularExpression kWs(QStringLiteral("\\s+"));

int parseFaceIndex(const QString &token, int vertex_count) {
  const qsizetype slash = token.indexOf(QLatin1Char('/'));
  const QString head = slash < 0 ? token : token.left(slash);
  if (head.isEmpty()) return -1;
  bool ok = false;
  int idx = head.toInt(&ok);
  if (!ok) return -1;
  if (idx < 0) idx = vertex_count + idx + 1;
  if (idx < 1 || idx > vertex_count) return -1;
  return idx - 1;
}

// Normal index of a face token ("v//vn" or "v/vt/vn"), or -1 when it has none.
int parseNormalIndex(const QString &token, int normal_count) {
  const QStringList parts = token.split(QLatin1Char('/'));
  if (parts.size() < 3 || parts[2].isEmpty()) return -1;
  bool ok = false;
  int idx = parts[2].toInt(&ok);
  if (!ok) return -1;
  if (idx < 0) idx = normal_count + idx + 1;
  if (idx < 1 || idx > normal_count) return -1;
  return idx - 1;
}

// Fills corner_normals from the file's normals; a corner without one gets the vertex's smooth normal.
void applyCornerNormals(MeshGeometry &g, const std::vector<float> &fileNormals,
                        const std::vector<int> &cornerNormal) {
  if (std::none_of(cornerNormal.begin(), cornerNormal.end(), [](int n) { return n >= 0; })) return;
  g.corner_normals.resize(g.faces.size() * 3);
  for (size_t c = 0; c < g.faces.size(); ++c) {
    const float *n = &g.normals[static_cast<size_t>(g.faces[c]) * 3];
    float len = 1.f;
    if (cornerNormal[c] >= 0) {
      const float *f = &fileNormals[static_cast<size_t>(cornerNormal[c]) * 3];
      const float fl = std::sqrt(f[0]*f[0] + f[1]*f[1] + f[2]*f[2]);
      if (fl > 1e-12f) { n = f; len = fl; }
    }
    for (size_t d = 0; d < 3; ++d) g.corner_normals[c * 3 + d] = n[d] / len;
  }
}

static QString stripBom(const QString &s) {
  if (!s.isEmpty() && s.at(0) == QChar(0xFEFF)) return s.mid(1);
  return s;
}

}

void compute_smooth_normals(MeshGeometry &g) {
  const int nV = g.vertex_count();
  const int nF = g.face_count();
  if (nV == 0 || nF == 0) return;
  g.normals.assign(static_cast<size_t>(nV) * 3, 0.0f);

  for (int fi = 0; fi < nF; ++fi) {
    const size_t fi3 = static_cast<size_t>(fi) * 3;
    const int idx[3] = { g.faces[fi3], g.faces[fi3+1], g.faces[fi3+2] };
    float p[3][3];
    for (int k = 0; k < 3; ++k) g.vertex(idx[k], p[k][0], p[k][1], p[k][2]);

    const float e01[3] = {p[1][0]-p[0][0], p[1][1]-p[0][1], p[1][2]-p[0][2]};
    const float e02[3] = {p[2][0]-p[0][0], p[2][1]-p[0][1], p[2][2]-p[0][2]};
    const float fn[3] = {
      e01[1]*e02[2] - e01[2]*e02[1],
      e01[2]*e02[0] - e01[0]*e02[2],
      e01[0]*e02[1] - e01[1]*e02[0]
    };
    const float fnLen = std::sqrt(fn[0]*fn[0] + fn[1]*fn[1] + fn[2]*fn[2]);
    if (fnLen < 1e-12f) continue;
    const float fn_n[3] = {fn[0]/fnLen, fn[1]/fnLen, fn[2]/fnLen};

    for (int k = 0; k < 3; ++k) {
      const int prev = (k + 2) % 3, next = (k + 1) % 3;
      float ep[3], en[3], lpSq = 0.f, lnSq = 0.f;
      for (int d = 0; d < 3; ++d) {
        ep[d] = p[prev][d] - p[k][d];
        en[d] = p[next][d] - p[k][d];
        lpSq += ep[d]*ep[d];
        lnSq += en[d]*en[d];
      }
      const float lp = std::sqrt(lpSq), ln = std::sqrt(lnSq);
      if (lp < 1e-12f || ln < 1e-12f) continue;
      const float cosA = std::clamp(
          (ep[0]*en[0] + ep[1]*en[1] + ep[2]*en[2]) / (lp * ln), -1.f, 1.f);
      const float angle = std::acos(cosA);

      const size_t o = static_cast<size_t>(idx[k]) * 3;
      g.normals[o]   += fn_n[0] * angle;
      g.normals[o+1] += fn_n[1] * angle;
      g.normals[o+2] += fn_n[2] * angle;
    }
  }

  for (int i = 0; i < nV; ++i) {
    const size_t o = static_cast<size_t>(i) * 3;
    const float L = std::sqrt(
        g.normals[o]*g.normals[o] + g.normals[o+1]*g.normals[o+1] + g.normals[o+2]*g.normals[o+2]);
    if (L > 1e-12f) { g.normals[o] /= L; g.normals[o+1] /= L; g.normals[o+2] /= L; }
    else             { g.normals[o+2] = 1.f; }
  }
}

QString transform_obj_normal_line(const QString &line, const std::array<int, 3> &axis,
                                  const std::array<double, 3> &factor) {
  const QStringList t = line.split(kWs, Qt::SkipEmptyParts);
  if (t.size() < 4 || t[0] != QLatin1String("vn")) return line;
  std::array<double, 3> in{}, out{};
  for (size_t i = 0; i < 3; ++i) {
    bool ok = false;
    in[i] = t[static_cast<int>(i) + 1].toDouble(&ok);
    if (!ok) return line;
  }
  for (size_t i = 0; i < 3; ++i) out[i] = in[static_cast<size_t>(axis[i])] * factor[i];
  const double len = std::sqrt(out[0]*out[0] + out[1]*out[1] + out[2]*out[2]);
  if (len < 1e-12) return line;
  return QStringLiteral("vn %1 %2 %3")
      .arg(out[0] / len, 0, 'f', 6).arg(out[1] / len, 0, 'f', 6).arg(out[2] / len, 0, 'f', 6);
}

MeshGeometry load_mesh_geometry_obj(const QString &path) {
  MeshGeometry g;
  QFile f(path);
  if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return g;
  QTextStream in(&f);

  bool firstLine = true;
  std::vector<float> fileNormals;   // "vn" records, three floats each
  std::vector<int>   cornerNormal;  // per face corner: index of its file normal, or -1
  while (!in.atEnd()) {
    QString line = in.readLine();

    if (firstLine) { line = stripBom(line); firstLine = false; }

    line = line.trimmed();

    while (line.endsWith(QLatin1Char('\\')) && !in.atEnd()) {
      line.chop(1);
      line += QLatin1Char(' ');
      line += in.readLine().trimmed();
    }

    if (line.isEmpty() || line.startsWith(QLatin1Char('#'))) continue;

    const QStringList tokens = line.split(kWs, Qt::SkipEmptyParts);
    if (tokens.isEmpty()) continue;
    const QString &cmd = tokens[0];

    if (cmd == QLatin1String("v")) {
      if (tokens.size() < 4) continue;
      bool ok1, ok2, ok3;
      const float x = tokens[1].toFloat(&ok1);
      const float y = tokens[2].toFloat(&ok2);
      const float z = tokens[3].toFloat(&ok3);
      if (!(ok1 && ok2 && ok3)) continue;
      g.verts.push_back(x); g.verts.push_back(y); g.verts.push_back(z);

    } else if (cmd == QLatin1String("vn")) {
      // A malformed record still takes its slot, so later indices stay right.
      for (int i = 1; i <= 3; ++i) fileNormals.push_back(tokens.size() > i ? tokens[i].toFloat() : 0.f);

    } else if (cmd == QLatin1String("f")) {
      if (tokens.size() < 4) { ++g.malformed_faces; continue; }
      const int vc = g.vertex_count();
      std::vector<int> ring, ringNormal;
      ring.reserve(static_cast<size_t>(tokens.size() - 1));
      const int nc = static_cast<int>(fileNormals.size() / 3);
      bool bad = false;
      for (int i = 1; i < tokens.size(); ++i) {
        const int idx = parseFaceIndex(tokens[i], vc);
        if (idx < 0) { bad = true; break; }
        ring.push_back(idx);
        ringNormal.push_back(parseNormalIndex(tokens[i], nc));
      }
      if (bad || ring.size() < 3) { ++g.malformed_faces; continue; }
      for (size_t i = 1; i + 1 < ring.size(); ++i) {
        g.faces.push_back(ring[0]);
        g.faces.push_back(ring[i]);
        g.faces.push_back(ring[i + 1]);
        cornerNormal.push_back(ringNormal[0]);
        cornerNormal.push_back(ringNormal[i]);
        cornerNormal.push_back(ringNormal[i + 1]);
      }
    }
  }

  g.valid = !g.verts.empty() && !g.faces.empty();
  if (g.valid) {
    compute_smooth_normals(g);
    applyCornerNormals(g, fileNormals, cornerNormal);
  }
  return g;
}

MeshGeometry load_mesh_geometry(const QString &path) {
  const QString ext = QFileInfo(path).suffix().toLower();
  if (ext == "obj") return load_mesh_geometry_obj(path);
  return MeshGeometry{};
}

}
