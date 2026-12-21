// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#pragma once

#include <QString>
#include <array>
#include <vector>

namespace carla_studio::vehicle_import {

struct MeshGeometry {
  bool valid = false;
  std::vector<float> verts;
  std::vector<float> normals;
  std::vector<int>   faces;
  // Per face corner (faces.size() * 3 floats), filled when the file has "vn" normals, so hard edges
  // survive. Vertices stay shared: wheel detection relies on that connectivity.
  std::vector<float> corner_normals;
  int  malformed_faces = 0;

  int  vertex_count() const { return static_cast<int>(verts.size() / 3); }
  int  face_count()   const { return static_cast<int>(faces.size() / 3); }
  bool has_normals()  const { return !normals.empty() && normals.size() == verts.size(); }
  bool has_corner_normals() const {
    return !corner_normals.empty() && corner_normals.size() == faces.size() * 3;
  }
  void vertex(int i, float &x, float &y, float &z) const {
    const size_t o = static_cast<size_t>(i) * 3;
    x = verts[o]; y = verts[o + 1]; z = verts[o + 2];
  }
};

MeshGeometry load_mesh_geometry(const QString &path);
MeshGeometry load_mesh_geometry_obj(const QString &path);

void compute_smooth_normals(MeshGeometry &g);

// An OBJ "vn" line after its vertices were reordered and scaled: out[i] = in[axis[i]] * factor[i],
// renormalised. factor is the reciprocal of the vertex scale on that axis (negative for a mirror).
// Any other line, or a malformed one, is returned unchanged.
QString transform_obj_normal_line(const QString &line, const std::array<int, 3> &axis,
                                  const std::array<double, 3> &factor);

}
