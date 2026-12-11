/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "LogLineBufferTests.h"

#include "gui/core/LogLineBuffer.h"

#include <QTest>

using deskflow::gui::LogLineBuffer;

namespace {

QStringList nonEmpty(const QStringList &lines)
{
  QStringList result;
  for (const auto &line : lines) {
    if (!line.isEmpty()) {
      result.append(line);
    }
  }
  return result;
}

} // namespace

void LogLineBufferTests::lineSplitAcrossReads_arrivesWholeOnce()
{
  LogLineBuffer buffer;

  const auto first = nonEmpty(buffer.append("INFO: first line\nINFO: cursor unlocked from "));
  const auto second = nonEmpty(buffer.append("current computer\nINFO: last line\n"));

  QCOMPARE(first, QStringList({QStringLiteral("INFO: first line")}));
  QCOMPARE(
      second,
      QStringList({QStringLiteral("INFO: cursor unlocked from current computer"), QStringLiteral("INFO: last line")})
  );
  QCOMPARE(buffer.takeRest(), QString());
}

void LogLineBufferTests::lineEndSplitAcrossReads_addsNoLine()
{
  LogLineBuffer buffer;

  auto lines = nonEmpty(buffer.append("INFO: first line\r"));
  lines += nonEmpty(buffer.append("\nINFO: second line\r\n"));

  QCOMPARE(lines, QStringList({QStringLiteral("INFO: first line"), QStringLiteral("INFO: second line")}));
}

void LogLineBufferTests::lineWithoutEnd_isTheRest()
{
  LogLineBuffer buffer;

  const auto lines = nonEmpty(buffer.append("INFO: first line\nINFO: exiting"));

  QCOMPARE(lines, QStringList({QStringLiteral("INFO: first line")}));
  QCOMPARE(buffer.takeRest(), QStringLiteral("INFO: exiting"));
  QCOMPARE(buffer.takeRest(), QString());
}

QTEST_MAIN(LogLineBufferTests)
