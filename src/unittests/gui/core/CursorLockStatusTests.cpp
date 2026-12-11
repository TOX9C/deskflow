/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CursorLockStatusTests.h"

#include "gui/core/CursorLockStatus.h"

#include <QTest>

using namespace deskflow::gui;

namespace {

std::optional<CursorLockStatus> locked(const QString &reason)
{
  return CursorLockStatus{true, reason};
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

QTEST_MAIN(CursorLockStatusTests)
