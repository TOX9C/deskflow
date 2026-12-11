/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "LogLineBuffer.h"

#include <QRegularExpression>

#include <algorithm>
#include <utility>

namespace deskflow::gui {

QStringList LogLineBuffer::append(const QByteArray &output)
{
  m_rest += output;
  const auto end = std::max(m_rest.lastIndexOf('\n'), m_rest.lastIndexOf('\r')) + 1;
  const auto text = QString::fromUtf8(m_rest.first(end));
  m_rest.remove(0, end);

  // a "\r\n" that two reads split yields an empty line, as an empty line in the output does
  static const QRegularExpression lineEnd(QStringLiteral("\r\n|\r|\n"));
  auto lines = text.split(lineEnd);
  lines.removeLast(); // the empty text after the last line ending
  return lines;
}

QString LogLineBuffer::takeRest()
{
  return QString::fromUtf8(std::exchange(m_rest, {}));
}

} // namespace deskflow::gui
