/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "GameLockTests.h"

#include "server/GameLock.h"

#include <QTest>

using namespace deskflow::server;

namespace {

const GameLockLists kLists{
    {"chrome.exe", "msedge.exe", "firefox.exe", "brave.exe", "opera.exe", "vlc.exe", "mpv.exe"}, {"Minecraft.exe"}
};

constexpr bool kOnPrimary = true;
constexpr bool kOnSecondary = false;

} // namespace

void GameLockTests::neverList_beatsAlwaysList()
{
  const GameLockLists lists{{"game.exe"}, {"game.exe"}};
  QCOMPARE(gameHoldingLock({"game.exe", true}, lists), std::nullopt);
}

void GameLockTests::alwaysList_locksWindowedApp()
{
  QCOMPARE(gameHoldingLock({"Minecraft.exe", false}, kLists), std::optional<std::string>("Minecraft.exe"));
}

void GameLockTests::neverList_beatsFullScreen()
{
  QCOMPARE(gameHoldingLock({"vlc.exe", true}, kLists), std::nullopt);
}

void GameLockTests::browserFullScreen_doesNotLock()
{
  QCOMPARE(gameHoldingLock({"chrome.exe", true}, kLists), std::nullopt);
}

void GameLockTests::borderlessGame_locks()
{
  QCOMPARE(gameHoldingLock({"valorant.exe", true}, kLists), std::optional<std::string>("valorant.exe"));
}

void GameLockTests::windowedApp_doesNotLock()
{
  QCOMPARE(gameHoldingLock({"valorant.exe", false}, kLists), std::nullopt);
}

void GameLockTests::exeNames_matchWithoutCase()
{
  QCOMPARE(gameHoldingLock({"Chrome.EXE", true}, kLists), std::nullopt);
  QCOMPARE(gameHoldingLock({"MINECRAFT.exe", false}, kLists), std::optional<std::string>("MINECRAFT.exe"));
}

void GameLockTests::unreadableExe_coveringMonitor_locks()
{
  QCOMPARE(gameHoldingLock({"", true}, kLists), std::optional<std::string>("unknown app"));
  QCOMPARE(gameHoldingLock({"", false}, kLists), std::nullopt);
}

void GameLockTests::autoLock_ignoredOnSecondary()
{
  const CursorLock lock{false, "valorant.exe"};
  QVERIFY(lock.active(kOnPrimary));
  QVERIFY(!lock.active(kOnSecondary));
  QCOMPARE(lock.reason(kOnSecondary), std::nullopt);
}

void GameLockTests::manualToggle_independentOfAutoLock()
{
  CursorLock lock{true, "valorant.exe"};
  QVERIFY(lock.active(kOnSecondary));

  lock.autoGame.reset();
  QVERIFY(lock.active(kOnPrimary));

  lock.manual = false;
  QVERIFY(!lock.active(kOnPrimary));

  lock.autoGame = "valorant.exe";
  QVERIFY(lock.active(kOnPrimary));
}

void GameLockTests::reason_namesTheSourceHoldingTheLock()
{
  QCOMPARE(CursorLock{}.reason(kOnPrimary), std::nullopt);
  QCOMPARE((CursorLock{false, "valorant.exe"}.reason(kOnPrimary)), std::optional<std::string>("game: valorant.exe"));
  QCOMPARE((CursorLock{true, std::nullopt}.reason(kOnPrimary)), std::optional<std::string>("manual"));
  QCOMPARE((CursorLock{true, "valorant.exe"}.reason(kOnPrimary)), std::optional<std::string>("manual"));
}

QTEST_MAIN(GameLockTests)
