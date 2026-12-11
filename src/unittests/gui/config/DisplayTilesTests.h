/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QObject>
#include <QTemporaryDir>

class DisplayTilesTests : public QObject
{
  Q_OBJECT
private Q_SLOTS:
  void initTestCase();
  void cellName_namesTheDisplay();
  void serverConfig_linksEachDisplayTile();
  void serverConfig_wholeComputerTilesWriteNamesAsBefore();
  void hasTile_allowsOneTilePerDisplay();
  void shareComputerSettings_keepsEachTilesDisplay();
  void settingsDialog_nameStopsMatching_showsTileSettingsAgain();
  void saveAndLoad_keepsDisplay();

private:
  QTemporaryDir m_settingsDir;
};
