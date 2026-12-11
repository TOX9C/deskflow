/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "DisplayTilesTests.h"

#include "common/Settings.h"
#include "gui/config/Computer.h"
#include "gui/config/ComputerList.h"
#include "gui/config/ServerConfig.h"
#include "gui/dialogs/ComputerSettingsDialog.h"

#include <QLineEdit>
#include <QSpinBox>
#include <QTest>
#include <QTextStream>

namespace {

struct Tile
{
  QString name;
  int display;
};

//! Saves a one-row layout the way the layout editor does, so a ServerConfig recalls it.
void saveLayout(const QList<Tile> &tiles)
{
  Settings::setValue(Settings::Server::GridWidth, static_cast<int>(tiles.size()));
  Settings::setValue(Settings::Server::GridHeight, 1);

  auto &settings = Settings::proxy();
  settings.beginGroup(QStringLiteral("internalConfig"));
  settings.beginWriteArray(QStringLiteral("screens"));
  for (int i = 0; i < tiles.size(); ++i) {
    settings.setArrayIndex(i);
    settings.setValue(QStringLiteral("name"), tiles[i].name);
    settings.setValue(QStringLiteral("display"), tiles[i].display);
  }
  settings.endArray();
  settings.endGroup();
}

QString linksOf(const ServerConfig &config)
{
  QString text;
  QTextStream stream(&text);
  stream << config;
  stream.flush();
  return text.section(QStringLiteral("end"), 0, 0);
}

//! Edits a computer setting the way the settings dialog does.
class EditedComputer : public Computer
{
public:
  explicit EditedComputer(const Computer &computer) : Computer(computer)
  {
  }
  using Computer::setSwitchCornerSize;
};

Computer tile(const QString &name, int display)
{
  Computer computer(name);
  computer.setDisplay(display);
  return computer;
}

} // namespace

void DisplayTilesTests::initTestCase()
{
  QVERIFY(m_settingsDir.isValid());
  // keep the first settings load away from the user's own settings
  qputenv("XDG_CONFIG_HOME", m_settingsDir.path().toUtf8());
  qputenv("XDG_STATE_HOME", m_settingsDir.path().toUtf8());
  Settings::setSettingsFile(m_settingsDir.filePath(QStringLiteral("Deskflow.conf")));
  Settings::setStateFile(m_settingsDir.filePath(QStringLiteral("Deskflow.state")));
  Settings::setValue(Settings::Core::ComputerName, QStringLiteral("Windows-PC"));
}

void DisplayTilesTests::cellName_namesTheDisplay()
{
  QCOMPARE(tile("MacBook-Air", Computer::kWholeComputer).cellName(), "MacBook-Air");
  QCOMPARE(tile("MacBook-Air", 2).cellName(), "MacBook-Air#2");
  QCOMPARE(tile("MacBook-Air", 2).label(), "MacBook-Air\nDisplay 2");
}

void DisplayTilesTests::serverConfig_linksEachDisplayTile()
{
  saveLayout({{"MacBook-Air", 1}, {"Windows-PC", 0}, {"MacBook-Air", 2}});

  const ServerConfig config;

  QCOMPARE(
      linksOf(config), "section: links\n"
                       "\tMacBook-Air#1:\n"
                       "\t\tright = Windows-PC\n"
                       "\tWindows-PC:\n"
                       "\t\tright = MacBook-Air#2\n"
                       "\t\tleft = MacBook-Air#1\n"
                       "\tMacBook-Air#2:\n"
                       "\t\tleft = Windows-PC\n"
  );
}

void DisplayTilesTests::serverConfig_wholeComputerTilesWriteNamesAsBefore()
{
  saveLayout({{"Windows-PC", 0}, {"MacBook-Air", 0}});

  const ServerConfig config;

  QCOMPARE(
      linksOf(config), "section: links\n"
                       "\tWindows-PC:\n"
                       "\t\tright = MacBook-Air\n"
                       "\tMacBook-Air:\n"
                       "\t\tleft = Windows-PC\n"
  );
}

void DisplayTilesTests::hasTile_allowsOneTilePerDisplay()
{
  ComputerList computers(3);
  computers.append(tile("MacBook-Air", 1));
  computers.append(tile("MacBook-Air", 2));
  const Computer *display1 = &computers[0];

  QVERIFY(computers.hasTile("MacBook-Air", 2));
  QVERIFY(!computers.hasTile("MacBook-Air", 3));
  QVERIFY(!computers.hasTile("MacBook-Air", Computer::kWholeComputer));
  // the tile being edited does not clash with itself
  QVERIFY(!computers.hasTile("MacBook-Air", 1, display1));
  QVERIFY(computers.hasTile("MacBook-Air", 2, display1));
}

void DisplayTilesTests::shareComputerSettings_keepsEachTilesDisplay()
{
  ComputerList computers(3);
  computers.append(tile("MacBook-Air", 1));
  computers.append(tile("Windows-PC", 0));
  computers.append(tile("MacBook-Air", 2));

  EditedComputer edited(computers[0]);
  edited.setSwitchCornerSize(42);
  computers[0] = edited;
  computers.shareComputerSettings(computers[0]);

  QCOMPARE(computers[2].switchCornerSize(), 42);
  QCOMPARE(computers[2].display(), 2);
  QCOMPARE(computers[0].display(), 1);
  QCOMPARE(computers[1].switchCornerSize(), 0);
}

void DisplayTilesTests::settingsDialog_nameStopsMatching_showsTileSettingsAgain()
{
  ComputerList computers(2);
  EditedComputer mac(tile("MacBook-Air", 1));
  mac.setSwitchCornerSize(42);
  computers.append(mac);
  EditedComputer laptop(tile("Laptop", 2));
  laptop.setSwitchCornerSize(7);
  computers.append(laptop);

  ComputerSettingsDialog dialog(nullptr, &computers[1], &computers);
  auto *name = dialog.findChild<QLineEdit *>(QStringLiteral("lineNameEdit"));
  auto *cornerSize = dialog.findChild<QSpinBox *>(QStringLiteral("sbSwitchCornerSize"));
  QVERIFY(name != nullptr && cornerSize != nullptr);

  // the user changes a setting, then renames the tile
  cornerSize->setValue(9);
  QTest::keyClicks(name, QStringLiteral("-2"));
  QCOMPARE(cornerSize->value(), 9);

  // a tile named after the Mac shows the Mac's settings
  name->clear();
  QTest::keyClicks(name, QStringLiteral("MacBook-Air"));
  QCOMPARE(cornerSize->value(), 42);

  // a name no other tile has shows this tile's own settings again
  QTest::keyClicks(name, QStringLiteral("-2"));
  QCOMPARE(cornerSize->value(), 7);
}

void DisplayTilesTests::saveAndLoad_keepsDisplay()
{
  const auto saved = tile("MacBook-Air", 2);
  auto &settings = Settings::proxy();
  settings.beginGroup(QStringLiteral("tileTest"));
  saved.saveSettings(settings);

  Computer loaded;
  loaded.loadSettings(settings);
  settings.endGroup();

  QCOMPARE(loaded.name(), "MacBook-Air");
  QCOMPARE(loaded.display(), 2);
}

QTEST_MAIN(DisplayTilesTests)
