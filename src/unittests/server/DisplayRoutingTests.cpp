/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "DisplayRoutingTests.h"

#include "common/Settings.h"
#include "server/Config.h"
#include "server/DisplayRouting.h"
#include "server/DisplayTarget.h"

#include <QTest>

#include <limits>
#include <map>
#include <sstream>

using deskflow::DisplayRect;
using namespace deskflow::server;

namespace {

const std::string kWindows = "Windows-PC";
const std::string kMac = "MacBook-Air";

// [ MacBook built-in ] [ Windows ] [ Mac external ]
// The Mac arranges its external monitor right of the built-in display, a little higher.
const DisplayRect kWindowsShape{0, 0, 1920, 1080};
const DisplayRect kBuiltIn{0, 0, 1440, 900};
const DisplayRect kExternal{1440, -180, 2560, 1440};
const DisplayRect kMacShape{0, -180, 4000, 1440};

//! The layout the GUI writes for the desk: [ MacBook-Air#1 ] [ Windows-PC ] [ MacBook-Air#2 ]
struct DeskLayout
{
  Config config{nullptr};
  std::map<std::string, ComputerGeometry> connected = {
      {kWindows, {kWindowsShape, {}}}, {kMac, {kMacShape, {kBuiltIn, kExternal}}}
  };

  DeskLayout()
  {
    config.addComputer(kWindows);
    config.addComputer(kMac);
    config.addDisplayCell(kMac, 1);
    config.addDisplayCell(kMac, 2);
    config.connect(kWindows, Direction::Left, 0.0f, 1.0f, "MacBook-Air#1", 0.0f, 1.0f);
    config.connect(kWindows, Direction::Right, 0.0f, 1.0f, "MacBook-Air#2", 0.0f, 1.0f);
    config.connect("MacBook-Air#1", Direction::Right, 0.0f, 1.0f, kWindows, 0.0f, 1.0f);
    config.connect("MacBook-Air#2", Direction::Left, 0.0f, 1.0f, kWindows, 0.0f, 1.0f);
  }

  DisplayRouter router() const
  {
    return DisplayRouter(config, [this](const std::string &computer) -> std::optional<ComputerGeometry> {
      const auto it = connected.find(computer);
      return it == connected.end() ? std::nullopt : std::optional(it->second);
    });
  }

  Region region(const std::string &cell) const
  {
    const auto found = router().region(cell);
    Q_ASSERT(found.has_value());
    return *found;
  }
};

} // namespace

void DisplayRoutingTests::initTestCase()
{
  // keep the settings the config reads away from the user's own
  QVERIFY(m_settingsDir.isValid());
  qputenv("XDG_CONFIG_HOME", m_settingsDir.path().toUtf8());
  qputenv("XDG_STATE_HOME", m_settingsDir.path().toUtf8());
}

void DisplayRoutingTests::windowsRightEdge_entersExternalDisplayLeftEdge()
{
  DeskLayout desk;
  int32_t x = 1920; // one pixel past the right edge of Windows
  int32_t y = 540;

  const auto dst = desk.router().mapToNeighbor(desk.region(kWindows), Direction::Right, x, y);

  QVERIFY(dst.has_value());
  QCOMPARE(dst->cell, "MacBook-Air#2");
  QCOMPARE(dst->bounds, kExternal);
  QCOMPARE(x, kExternal.x);
  QCOMPARE(y, 540); // halfway down Windows is halfway down the external display
}

void DisplayRoutingTests::windowsLeftEdge_entersBuiltInDisplayRightEdge()
{
  DeskLayout desk;
  int32_t x = -1;
  int32_t y = 0;

  const auto dst = desk.router().mapToNeighbor(desk.region(kWindows), Direction::Left, x, y);

  QVERIFY(dst.has_value());
  QCOMPARE(dst->cell, "MacBook-Air#1");
  QCOMPARE(dst->bounds, kBuiltIn);
  QCOMPARE(x, kBuiltIn.x + kBuiltIn.w - 1);
  QCOMPARE(y, 0);
}

void DisplayRoutingTests::externalDisplayLeftEdge_returnsToWindows()
{
  DeskLayout desk;
  int32_t x = kExternal.x - 1;
  int32_t y = 540;

  const auto dst = desk.router().mapToNeighbor(desk.region("MacBook-Air#2"), Direction::Left, x, y);

  QVERIFY(dst.has_value());
  QCOMPARE(dst->cell, kWindows);
  QCOMPARE(x, kWindowsShape.w - 1);
  QCOMPARE(y, 540);
}

void DisplayRoutingTests::builtInDisplayRightEdge_returnsToWindows()
{
  DeskLayout desk;
  int32_t x = kBuiltIn.x + kBuiltIn.w;
  int32_t y = 450;

  const auto dst = desk.router().mapToNeighbor(desk.region("MacBook-Air#1"), Direction::Right, x, y);

  QVERIFY(dst.has_value());
  QCOMPARE(dst->cell, kWindows);
  QCOMPARE(x, 0);
  QCOMPARE(y, 540);
}

void DisplayRoutingTests::displaysDoNotLinkToEachOther()
{
  DeskLayout desk;
  int32_t x = kBuiltIn.x - 1;
  int32_t y = 450;

  QVERIFY(!desk.router().mapToNeighbor(desk.region("MacBook-Air#1"), Direction::Left, x, y).has_value());
  QVERIFY(!desk.router().mapToNeighbor(desk.region("MacBook-Air#2"), Direction::Right, x, y).has_value());
}

void DisplayRoutingTests::missingDisplay_usesWholeComputer()
{
  DeskLayout desk;
  // the external monitor is unplugged: the Mac reports its built-in display only
  desk.connected[kMac] = {kBuiltIn, {kBuiltIn}};
  int32_t x = 1920;
  int32_t y = 540;

  const auto dst = desk.router().mapToNeighbor(desk.region(kWindows), Direction::Right, x, y);

  QVERIFY(dst.has_value());
  QCOMPARE(dst->cell, "MacBook-Air#2");
  QCOMPARE(dst->bounds, kBuiltIn);
  QCOMPARE(x, kBuiltIn.x);

  // the cell keeps its links, so the cursor can come back
  int32_t xBack = kBuiltIn.x - 1;
  int32_t yBack = 450;
  const auto back = desk.router().mapToNeighbor(*dst, Direction::Left, xBack, yBack);
  QVERIFY(back.has_value());
  QCOMPARE(back->cell, kWindows);
}

void DisplayRoutingTests::noDisplayList_usesWholeComputer()
{
  DeskLayout desk;
  // a client older than protocol 1.9 never sends DDSP
  desk.connected[kMac] = {kMacShape, {}};

  QCOMPARE(desk.region("MacBook-Air#1").bounds, kMacShape);
  QCOMPARE(desk.region("MacBook-Air#2").bounds, kMacShape);
  QCOMPARE(cursorBounds({kMacShape, {}}, 2), kMacShape);
  QCOMPARE(cursorBounds({kMacShape, {kBuiltIn, kExternal}}, std::nullopt), kMacShape);
  QCOMPARE(cursorBounds({kMacShape, {kBuiltIn, kExternal}}, 2), kExternal);
}

void DisplayRoutingTests::wholeComputerCell_routesAsBefore()
{
  // the layout every release before split displays writes: the Mac as one tile
  Config config(nullptr);
  config.addComputer(kWindows);
  config.addComputer(kMac);
  config.connect(kWindows, Direction::Right, 0.0f, 1.0f, kMac, 0.0f, 1.0f);
  config.connect(kMac, Direction::Left, 0.0f, 1.0f, kWindows, 0.0f, 1.0f);
  const std::map<std::string, ComputerGeometry> connected = {
      {kWindows, {kWindowsShape, {}}}, {kMac, {kMacShape, {kBuiltIn, kExternal}}}
  };
  const DisplayRouter router(config, [&connected](const std::string &computer) -> std::optional<ComputerGeometry> {
    const auto it = connected.find(computer);
    return it == connected.end() ? std::nullopt : std::optional(it->second);
  });

  int32_t x = 1920;
  int32_t y = 540;
  const auto dst = router.mapToNeighbor(*router.region(kWindows), Direction::Right, x, y);

  QVERIFY(dst.has_value());
  QCOMPARE(dst->cell, kMac);
  QCOMPARE(dst->bounds, kMacShape);
  // the entry point of the original algorithm: left edge of the whole shape, same fraction down
  QCOMPARE(x, kMacShape.x);
  QCOMPARE(y, static_cast<int32_t>((540.5f / 1080.0f) * 1440.0f) + kMacShape.y);
}

void DisplayRoutingTests::displayAt_linkedWholeComputer_keepsCursorOffDisplayCells()
{
  // [ MacBook-Air ] [ Windows-PC ] [ MacBook-Air#2 ]: the left edge of
  // Windows enters the whole Mac, the right edge the external display only
  DeskLayout desk;
  desk.config = Config(nullptr);
  desk.config.addComputer(kWindows);
  desk.config.addComputer(kMac);
  desk.config.addDisplayCell(kMac, 2);
  desk.config.connect(kWindows, Direction::Left, 0.0f, 1.0f, kMac, 0.0f, 1.0f);
  desk.config.connect(kMac, Direction::Right, 0.0f, 1.0f, kWindows, 0.0f, 1.0f);
  desk.config.connect(kWindows, Direction::Right, 0.0f, 1.0f, "MacBook-Air#2", 0.0f, 1.0f);
  desk.config.connect("MacBook-Air#2", Direction::Left, 0.0f, 1.0f, kWindows, 0.0f, 1.0f);

  int32_t x = 100;
  int32_t y = 100;
  QCOMPARE(desk.router().displayAt(kMac, x, y), std::nullopt);
  QCOMPARE(x, 100);
  QCOMPARE(y, 100);

  x = 2000;
  QCOMPARE(desk.router().displayAt(kMac, x, y), std::optional<uint8_t>(2));
  QCOMPARE(x, 2000);
}

void DisplayRoutingTests::displayAt_extremeDisplayCoordinates_picksNearestDisplay()
{
  // the far display's squared distance exceeds int64, so a wrapped sum would
  // make it look nearest
  DeskLayout desk;
  const int32_t min = std::numeric_limits<int32_t>::min();
  desk.connected[kMac].displays = {{min, min, 1, 1}, {0, 0, 1, 1}};

  int32_t x = 32766;
  int32_t y = 32766;
  QCOMPARE(desk.router().displayAt(kMac, x, y), std::optional<uint8_t>(2));
  QCOMPARE(x, 0);
  QCOMPARE(y, 0);
}

void DisplayRoutingTests::disconnectedComputer_hasNoNeighbor()
{
  DeskLayout desk;
  desk.connected.erase(kMac);
  int32_t x = 1920;
  int32_t y = 540;

  QVERIFY(!desk.router().region("MacBook-Air#2").has_value());
  QVERIFY(!desk.router().mapToNeighbor(desk.region(kWindows), Direction::Right, x, y).has_value());
}

void DisplayRoutingTests::displayTarget_parsesCellNames_data()
{
  QTest::addColumn<QString>("cell");
  QTest::addColumn<QString>("computer");
  QTest::addColumn<int>("display");

  QTest::newRow("whole computer") << "MacBook-Air" << "MacBook-Air" << 0;
  QTest::newRow("display 2") << "MacBook-Air#2" << "MacBook-Air" << 2;
  QTest::newRow("display 255") << "pc.local#255" << "pc.local" << 255;
  QTest::newRow("display 0 is not a display") << "pc#0" << "pc#0" << 0;
  QTest::newRow("display 256 is not a display") << "pc#256" << "pc#256" << 0;
  QTest::newRow("not a number") << "pc#two" << "pc#two" << 0;
  QTest::newRow("no number") << "pc#" << "pc#" << 0;
  QTest::newRow("no computer") << "#2" << "#2" << 0;
}

void DisplayRoutingTests::displayTarget_parsesCellNames()
{
  QFETCH(QString, cell);
  QFETCH(QString, computer);
  QFETCH(int, display);

  const auto target = DisplayTarget::parse(cell.toStdString());
  QCOMPARE(QString::fromStdString(target.computer), computer);
  QCOMPARE(target.display.value_or(0), display);
  QCOMPARE(QString::fromStdString(target.cell()), cell);
}

void DisplayRoutingTests::configText_readsDisplayCellsAndComments()
{
  // the server knows computers from the settings the GUI writes
  Settings::setValue(Settings::Computer::Name.arg(QString::fromStdString(kWindows)), QString::fromStdString(kWindows));
  Settings::setValue(Settings::Computer::Name.arg(QString::fromStdString(kMac)), QString::fromStdString(kMac));

  std::istringstream text(
      "# the desk\n"
      "section: links\n"
      "\tWindows-PC:\n"
      "\t\tleft = MacBook-Air#1 # built-in display\n"
      "\t\tright = MacBook-Air#2\n"
      "\tMacBook-Air#1:\n"
      "\t\tright = Windows-PC\n"
      "\tMacBook-Air#2:\n"
      "\t\tleft = Windows-PC\n"
      "end\n"
  );
  Config config(nullptr);
  text >> config;

  QVERIFY(config.isComputer(kMac));
  QCOMPARE(config.getNeighbor(kWindows, Direction::Left, 0.5f, nullptr), "MacBook-Air#1");
  QCOMPARE(config.getNeighbor(kWindows, Direction::Right, 0.5f, nullptr), "MacBook-Air#2");
  QCOMPARE(config.getNeighbor("MacBook-Air#1", Direction::Right, 0.5f, nullptr), kWindows);
  QCOMPARE(config.getNeighbor("MacBook-Air#2", Direction::Left, 0.5f, nullptr), kWindows);
  QVERIFY(config.getNeighbor("MacBook-Air#1", Direction::Left, 0.5f, nullptr).empty());
}

QTEST_MAIN(DisplayRoutingTests)
