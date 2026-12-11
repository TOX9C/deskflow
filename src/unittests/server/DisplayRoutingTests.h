/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Log.h"

#include <QObject>
#include <QTemporaryDir>

class DisplayRoutingTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void windowsRightEdge_entersExternalDisplayLeftEdge();
  void windowsLeftEdge_entersBuiltInDisplayRightEdge();
  void externalDisplayLeftEdge_returnsToWindows();
  void builtInDisplayRightEdge_returnsToWindows();
  void displaysDoNotLinkToEachOther();
  void missingDisplay_usesWholeComputer();
  void noDisplayList_usesWholeComputer();
  void wholeComputerCell_routesAsBefore();
  void displayAt_linkedWholeComputer_keepsCursorOffDisplayCells();
  void displayAt_extremeDisplayCoordinates_picksNearestDisplay();
  void disconnectedComputer_hasNoNeighbor();
  void displayTarget_parsesCellNames_data();
  void displayTarget_parsesCellNames();
  void configText_readsDisplayCellsAndComments();

private:
  Log m_log;
  QTemporaryDir m_settingsDir;
};
