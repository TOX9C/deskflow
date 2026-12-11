/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>

class CursorLockStatusTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void gameLock_readsLockAndGame();
  void manualLock_readsLockAndReason();
  void unlock_readsUnlocked();
  void lineWithoutReason_readsLock();
  void otherLines_readNothing_data();
  void otherLines_readNothing();
  void text_namesComputerAndReason();
  void logEndingLocked_readsLock();
  void logEndingUnlocked_readsUnlocked();
  void logWithoutLockLine_readsNothing();
  void lockLineFarFromEnd_readsLock();
  void lockLineInRotatedLog_readsLock();
  void rotatedLogOfEarlierRun_readsNothing();
  void logLongerThanWindow_ignoresRotatedLog();
  void lockLineStartingWindow_readsLock();
  void missingLog_readsNothing();
  void coreStartLine_beginsRun();
  void lockFromEarlierRun_readsNothing();
  void lockAfterCoreStart_readsLock();
  void runningServer_recoversLock();
  void runningClient_recoversNothing();
  void stoppedServer_recoversNothing();
};
