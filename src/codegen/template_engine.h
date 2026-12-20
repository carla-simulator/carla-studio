// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later
//
// A small Mustache-style template engine for the code-generation templates. It knows:
//   {{name}}             the value of name (looked up from the innermost section outwards)
//   {{#name}}...{{/name}} a list: once per item; true / non-empty: once; false / empty / missing: skipped
//   {{^name}}...{{/name}} the opposite: once when name is false, empty or missing
//   {{! text }}          a comment
// Inside a list every item also has @index (0-based), @first and @last, so a template can write
// separators ({{^@last}},{{/@last}}). A tag alone on its line takes the whole line with it, so
// sections do not leave blank lines. Nothing is escaped: templates produce source code, not HTML.

#pragma once

#include <QString>
#include <QVariant>

namespace studio::codegen {

// Renders tmpl with ctx. On a malformed template (an unclosed or mismatched section) returns an
// empty string and sets *error.
QString renderTemplate(const QString &tmpl, const QVariantMap &ctx, QString *error = nullptr);

}  // namespace studio::codegen
