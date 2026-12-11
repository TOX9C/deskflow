/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CursorLockStatusTests.h"

#include "gui/core/CursorLockStatus.h"

#include <QFile>
#include <QTemporaryDir>
#include <QTest>

using namespace deskflow::gui;

namespace {

std::optional<CursorLockStatus> locked(const QString &reason)
{
  return CursorLockStatus{true, reason};
}

QString writeLog(const QTemporaryDir &dir, const QByteArray &text)
{
  const auto path = dir.filePath(QStringLiteral("core.log"));
  QFile file(path);
  if (!file.open(QIODevice::WriteOnly) || file.write(text) != text.size()) {
    qFatal("can't write the test log");
  }
  return path;
}

} // namespace

void CursorLockStatusTests::gameLock_readsLockAndGame()
{
  const auto line =
      QStringLiteral("[2026-12-11T05:30:00.123] INFO: cursor locked to current computer (game: valorant.exe)");
  QCOMPARE(parseCursorLockLine(line), locked("game: valorant.exe"));
}

void CursorLockStatusTests::manualLock_readsLockAndReason()
{
  const auto line = QStringLiteral("[2026-12-11T05:30:00.123] INFO: cursor locked to current computer (manual)");
  QCOMPARE(parseCursorLockLine(line), locked("manual"));
}

void CursorLockStatusTests::unlock_readsUnlocked()
{
  const auto line = QStringLiteral("[2026-12-11T05:30:00.123] INFO: cursor unlocked from current computer");
  QCOMPARE(parseCursorLockLine(line), std::optional<CursorLockStatus>(CursorLockStatus{}));
}

void CursorLockStatusTests::lineWithoutReason_readsLock()
{
  // an older server logs the lock without a reason
  const auto line = QStringLiteral("[2026-12-11T05:30:00.123] INFO: cursor locked to current computer");
  QCOMPARE(parseCursorLockLine(line), locked(QString()));
}

void CursorLockStatusTests::otherLines_readNothing_data()
{
  QTest::addColumn<QString>("line");
  QTest::newRow(
      "scroll lock hint"
  ) << "[2026-12-11T05:30:00.123] INFO: cursor is locked to computer, check scroll lock key";
  QTest::newRow("switch") << "[2026-12-11T05:30:00.123] INFO: switch from \"Windows-PC\" to \"MacBook-Air\" at 0,540";
  QTest::newRow("startup") << "[2026-12-11T05:30:00.123] INFO: scroll lock is on, locking cursor to computer";
  QTest::newRow("source location") << "\tsrc/lib/server/Server.cpp:1320";
}

void CursorLockStatusTests::otherLines_readNothing()
{
  QFETCH(QString, line);
  QCOMPARE(parseCursorLockLine(line), std::nullopt);
}

void CursorLockStatusTests::text_namesComputerAndReason()
{
  QCOMPARE(
      cursorLockText("Windows-PC", {true, "game: valorant.exe"}),
      QStringLiteral("Locked to Windows-PC (game: valorant.exe)")
  );
  QCOMPARE(cursorLockText("Windows-PC", {true, "manual"}), QStringLiteral("Locked to Windows-PC (manual)"));
  QCOMPARE(cursorLockText("Windows-PC", {true, QString()}), QStringLiteral("Locked to Windows-PC"));
  QCOMPARE(cursorLockText("Windows-PC", {}), QString());
}

void CursorLockStatusTests::logEndingLocked_readsLock()
{
  QTemporaryDir dir;
  const auto path = writeLog(
      dir, "[2026-12-11T05:30:00.123] INFO: cursor unlocked from current computer\r\n"
           "[2026-12-11T05:31:00.123] INFO: cursor locked to current computer (game: valorant.exe)\r\n"
           "[2026-12-11T05:31:00.456] INFO: switch from \"Windows-PC\" to \"MacBook-Air\" at 0,540\r\n"
  );
  QCOMPARE(lastCursorLockInLog(path), locked("game: valorant.exe"));
}

void CursorLockStatusTests::logEndingUnlocked_readsUnlocked()
{
  QTemporaryDir dir;
  const auto path = writeLog(
      dir, "[2026-12-11T05:31:00.123] INFO: cursor locked to current computer (game: valorant.exe)\n"
           "[2026-12-11T05:32:00.123] INFO: cursor unlocked from current computer\n"
  );
  QCOMPARE(lastCursorLockInLog(path), std::optional<CursorLockStatus>(CursorLockStatus{}));
}

void CursorLockStatusTests::logWithoutLockLine_readsNothing()
{
  QTemporaryDir dir;
  const auto path = writeLog(dir, "[2026-12-11T05:30:00.123] INFO: started server, waiting for clients\n");
  QCOMPARE(lastCursorLockInLog(path), std::nullopt);
}

void CursorLockStatusTests::lockLineFarFromEnd_readsNothing()
{
  // only the end of the log is read, so a long log costs no more than a short one
  QTemporaryDir dir;
  QByteArray text = "[2026-12-11T05:31:00.123] INFO: cursor locked to current computer (manual)\n";
  const QByteArray other = "[2026-12-11T05:31:00.456] DEBUG: keep alive\n";
  while (text.size() < 1024 * 1024) {
    text += other;
  }
  QCOMPARE(lastCursorLockInLog(writeLog(dir, text)), std::nullopt);
}

void CursorLockStatusTests::lockLineStartingWindow_readsLock()
{
  // the part of the log that is read can begin exactly where the lock line begins
  QTemporaryDir dir;
  const QByteArray other = "[2026-12-11T05:31:00.456] DEBUG: keep alive\n";
  QByteArray window = "[2026-12-11T05:31:00.123] INFO: cursor locked to current computer (manual)\n";
  while (window.size() + other.size() <= kCursorLockLogWindow) {
    window += other;
  }
  window += QByteArray(kCursorLockLogWindow - window.size() - 1, 'x') + '\n';
  QCOMPARE(lastCursorLockInLog(writeLog(dir, other + window)), locked("manual"));
}

void CursorLockStatusTests::missingLog_readsNothing()
{
  QTemporaryDir dir;
  QCOMPARE(lastCursorLockInLog(dir.filePath(QStringLiteral("missing.log"))), std::nullopt);
}

QTEST_MAIN(CursorLockStatusTests)
