/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "base/Log.h"

#include <QObject>

class DisplayProtocolTests : public QObject
{
  Q_OBJECT

private Q_SLOTS:
  void initTestCase();
  void sendDisplays_wireFormat();
  void sendDisplays_serverReceivesList();
  void noDisplayList_serverReportsNone();
  void newDisplayList_serverAnnouncesShapeChange();
  void invalidDisplayList_serverKeepsConnectionAndPreviousList();
  void displayEndPastInt32_serverKeepsConnectionAndPreviousList_data();
  void displayEndPastInt32_serverKeepsConnectionAndPreviousList();
  void orderDisplays_leftToRightThenTopToBottom();

private:
  Log m_log;
};
