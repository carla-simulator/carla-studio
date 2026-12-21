// Copyright (C) 2026 Abdul, Hashim.
//
// This file is part of CARLA Studio.
// Licensed under the GNU Affero General Public License v3 or later -
// see <LICENSE> at the project root or
// <https://www.gnu.org/licenses/agpl-3.0.html> for the full text.
// SPDX-License-Identifier: AGPL-3.0-or-later

#include "codegen/template_engine.h"

#include <QList>
#include <QVariantList>

namespace studio::codegen {

namespace {

struct Token {
  enum Kind { Text, Var, Open, Inverted, Close } kind = Text;
  QString text;   // the literal text, or the tag name
};

bool isStandaloneKind(QChar c) { return c == QLatin1Char('#') || c == QLatin1Char('^') || c == QLatin1Char('/') || c == QLatin1Char('!'); }

// Splits the template into text and tags. A section, close or comment tag that is the only thing
// on its line swallows that line's indentation and newline.
QList<Token> tokenize(const QString &t) {
  QList<Token> out;
  qsizetype pos = 0;
  QString pending;
  while (pos < t.size()) {
    const qsizetype open = t.indexOf(QLatin1String("{{"), pos);
    if (open < 0) { pending += t.mid(pos); break; }
    const qsizetype close = t.indexOf(QLatin1String("}}"), open + 2);
    if (close < 0) { pending += t.mid(pos); break; }
    QString before = t.mid(pos, open - pos);
    const QString tag = t.mid(open + 2, close - open - 2).trimmed();
    qsizetype next = close + 2;
    if (!tag.isEmpty() && isStandaloneKind(tag.at(0))) {
      // Standalone: only whitespace between the previous newline (or start) and the tag, and
      // only whitespace up to the next newline (or end).
      const qsizetype lineStart = t.lastIndexOf(QLatin1Char('\n'), open - 1) + 1;
      bool leftBlank = true;
      for (qsizetype i = lineStart; i < open; ++i)
        if (!t.at(i).isSpace()) { leftBlank = false; break; }
      qsizetype lineEnd = next;
      bool rightBlank = true;
      while (lineEnd < t.size() && t.at(lineEnd) != QLatin1Char('\n')) {
        if (!t.at(lineEnd).isSpace()) { rightBlank = false; break; }
        ++lineEnd;
      }
      if (leftBlank && rightBlank) {
        const qsizetype keep = qMax<qsizetype>(0, lineStart - pos);
        before = before.left(keep);
        next = lineEnd < t.size() ? lineEnd + 1 : lineEnd;
      }
    }
    pending += before;
    if (!pending.isEmpty()) { out.push_back({Token::Text, pending}); pending.clear(); }
    if (!tag.isEmpty()) {
      const QChar k = tag.at(0);
      if (k == QLatin1Char('!')) {
        // comment
      } else if (k == QLatin1Char('#')) {
        out.push_back({Token::Open, tag.mid(1).trimmed()});
      } else if (k == QLatin1Char('^')) {
        out.push_back({Token::Inverted, tag.mid(1).trimmed()});
      } else if (k == QLatin1Char('/')) {
        out.push_back({Token::Close, tag.mid(1).trimmed()});
      } else {
        out.push_back({Token::Var, tag});
      }
    }
    pos = next;
  }
  if (!pending.isEmpty()) out.push_back({Token::Text, pending});
  return out;
}

QVariant lookup(const QList<QVariant> &stack, const QString &name) {
  if (name == QLatin1String(".")) return stack.isEmpty() ? QVariant() : stack.last();
  for (qsizetype i = stack.size() - 1; i >= 0; --i) {
    const QVariant &frame = stack.at(i);
    if (frame.typeId() == QMetaType::QVariantMap) {
      const QVariantMap m = frame.toMap();
      const auto it = m.constFind(name);
      if (it != m.constEnd()) return it.value();
    }
  }
  return {};
}

bool truthy(const QVariant &v) {
  if (!v.isValid() || v.isNull()) return false;
  switch (v.typeId()) {
    case QMetaType::Bool: return v.toBool();
    case QMetaType::QVariantList: return !v.toList().isEmpty();
    case QMetaType::QString: return !v.toString().isEmpty();
    case QMetaType::Int: case QMetaType::LongLong: case QMetaType::UInt: case QMetaType::ULongLong:
      return v.toLongLong() != 0;
    case QMetaType::Double: return v.toDouble() != 0.0;
    default: return true;
  }
}

QString scalarText(const QVariant &v) {
  if (v.typeId() == QMetaType::Bool) return v.toBool() ? QStringLiteral("true") : QStringLiteral("false");
  if (v.typeId() == QMetaType::Double) {
    const double d = v.toDouble();
    if (d == static_cast<double>(static_cast<qint64>(d)) && qAbs(d) < 1e15)
      return QString::number(static_cast<qint64>(d));
    return QString::number(d, 'g', 17);
  }
  return v.toString();
}

// Renders tokens [begin, end) and returns false on a section mismatch.
bool render(const QList<Token> &toks, qsizetype begin, qsizetype end, QList<QVariant> &stack, QString &out,
            QString *error) {
  for (qsizetype i = begin; i < end; ++i) {
    const Token &tk = toks.at(i);
    if (tk.kind == Token::Text) { out += tk.text; continue; }
    if (tk.kind == Token::Var) { out += scalarText(lookup(stack, tk.text)); continue; }
    if (tk.kind == Token::Close) {
      if (error) *error = QStringLiteral("unexpected {{/%1}}").arg(tk.text);
      return false;
    }
    // Find the matching close tag.
    int depth = 0;
    qsizetype j = i + 1;
    for (; j < end; ++j) {
      const Token &x = toks.at(j);
      if ((x.kind == Token::Open || x.kind == Token::Inverted) && x.text == tk.text) ++depth;
      if (x.kind == Token::Close && x.text == tk.text) {
        if (depth == 0) break;
        --depth;
      }
    }
    if (j >= end) {
      if (error) *error = QStringLiteral("{{%1%2}} is never closed").arg(tk.kind == Token::Open ? "#" : "^", tk.text);
      return false;
    }
    const QVariant v = lookup(stack, tk.text);
    if (tk.kind == Token::Inverted) {
      if (!truthy(v) && !render(toks, i + 1, j, stack, out, error)) return false;
    } else if (v.typeId() == QMetaType::QVariantList) {
      const QVariantList items = v.toList();
      for (qsizetype n = 0; n < items.size(); ++n) {
        QVariant item = items.at(n);
        QVariantMap frame = item.typeId() == QMetaType::QVariantMap ? item.toMap() : QVariantMap{{QStringLiteral("."), item}};
        frame.insert(QStringLiteral("@index"), static_cast<int>(n));
        frame.insert(QStringLiteral("@first"), n == 0);
        frame.insert(QStringLiteral("@last"), n == items.size() - 1);
        stack.push_back(frame);
        const bool ok = render(toks, i + 1, j, stack, out, error);
        stack.pop_back();
        if (!ok) return false;
      }
    } else if (truthy(v)) {
      if (v.typeId() == QMetaType::QVariantMap) stack.push_back(v);
      const bool ok = render(toks, i + 1, j, stack, out, error);
      if (v.typeId() == QMetaType::QVariantMap) stack.pop_back();
      if (!ok) return false;
    }
    i = j;
  }
  return true;
}

}  // namespace

QString renderTemplate(const QString &tmpl, const QVariantMap &ctx, QString *error) {
  const QList<Token> toks = tokenize(tmpl);
  QList<QVariant> stack{ctx};
  QString out;
  if (!render(toks, 0, toks.size(), stack, out, error)) return {};
  return out;
}

}  // namespace studio::codegen
