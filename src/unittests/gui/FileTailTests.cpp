/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "FileTailTests.h"

#include "gui/FileTail.h"

#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using deskflow::gui::FileTail;

namespace {

void append(const QString &path, const QByteArray &text)
{
  QFile file(path);
  QVERIFY(file.open(QIODevice::Append));
  QCOMPARE(file.write(text), text.size());
}

// what the file watcher does when the file grows
void notifyChanged(FileTail &tail, const QString &path)
{
  QVERIFY(QMetaObject::invokeMethod(&tail, "handleFileChanged", Q_ARG(QString, path)));
}

QStringList received(const QSignalSpy &spy)
{
  QStringList lines;
  for (const auto &arguments : spy) {
    lines.append(arguments.at(0).toString());
  }
  return lines;
}

} // namespace

void FileTailTests::lineWrittenInTwoParts_arrivesWhole()
{
  QTemporaryDir dir;
  const auto path = dir.filePath(QStringLiteral("core.log"));
  append(path, "");
  FileTail tail(path);
  QSignalSpy spy(&tail, &FileTail::newLine);

  append(path, "INFO: first line\r\nINFO: cursor unlocked from ");
  notifyChanged(tail, path);
  append(path, "current computer\r\n");
  notifyChanged(tail, path);

  QCOMPARE(
      received(spy),
      QStringList({QStringLiteral("INFO: first line"), QStringLiteral("INFO: cursor unlocked from current computer")})
  );
}

void FileTailTests::existingContent_isNotSent()
{
  QTemporaryDir dir;
  const auto path = dir.filePath(QStringLiteral("core.log"));
  append(path, "INFO: written before the tail\n");
  FileTail tail(path);
  QSignalSpy spy(&tail, &FileTail::newLine);

  append(path, "INFO: written after\n");
  notifyChanged(tail, path);

  QCOMPARE(received(spy), QStringList({QStringLiteral("INFO: written after")}));
}

QTEST_MAIN(FileTailTests)
