/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>

class GameLockTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void neverList_beatsAlwaysList();
  void alwaysList_locksWindowedApp();
  void neverList_beatsFullScreen();
  void browserFullScreen_doesNotLock();
  void borderlessGame_locks();
  void windowedApp_doesNotLock();
  void exeNames_matchWithoutCase();
  void unreadableExe_coveringMonitor_locks();
  void autoLock_ignoredOnSecondary();
  void manualToggle_independentOfAutoLock();
  void reason_namesTheSourceHoldingTheLock();
};
