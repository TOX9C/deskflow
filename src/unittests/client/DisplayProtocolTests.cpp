/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "DisplayProtocolTests.h"

#include "base/Event.h"
#include "base/IEventQueue.h"
#include "client/Client.h"
#include "client/ServerProxy1_9.h"
#include "deskflow/AppUtil.h"
#include "deskflow/Displays.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"
#include "io/IStream.h"
#include "server/ClientProxy1_9.h"

#include <QByteArray>
#include <QTest>

#include <algorithm>
#include <cstring>
#include <functional>
#include <limits>
#include <map>
#include <string>
#include <vector>

using deskflow::DisplayRect;

Q_DECLARE_METATYPE(DisplayRect)

namespace {

class TestAppUtil : public AppUtil
{
public:
  int run() override
  {
    return 0;
  }

  std::vector<std::string> getKeyboardLayoutList() override
  {
    return {"en"};
  }

  std::string getCurrentLanguageCode() override
  {
    return "en";
  }
};

//! A stream whose writes can be read back, like one end of a socket pair.
class LoopbackStream : public deskflow::IStream
{
public:
  QByteArray takeWritten()
  {
    auto bytes = m_written;
    m_written.clear();
    return bytes;
  }

  void deliver(const QByteArray &bytes)
  {
    m_incoming.append(bytes);
  }

  uint32_t read(void *buffer, uint32_t size) override
  {
    const auto n = static_cast<uint32_t>(std::min<qsizetype>(size, m_incoming.size()));
    if (buffer != nullptr) {
      std::memcpy(buffer, m_incoming.constData(), n);
    }
    m_incoming.remove(0, n);
    return n;
  }

  void write(const void *buffer, uint32_t n) override
  {
    m_written.append(static_cast<const char *>(buffer), n);
  }

  void close() override
  {
    m_closed = true;
  }

  void flush() override
  {
  }

  void shutdownInput() override
  {
  }

  void shutdownOutput() override
  {
  }

  void *getEventTarget() const override
  {
    return const_cast<LoopbackStream *>(this);
  }

  bool isReady() const override
  {
    return !m_incoming.isEmpty();
  }

  uint32_t getSize() const override
  {
    return static_cast<uint32_t>(m_incoming.size());
  }

  bool closed() const
  {
    return m_closed;
  }

private:
  QByteArray m_written;
  QByteArray m_incoming;
  bool m_closed = false;
};

//! Keeps handlers so a test can deliver stream events to them.
class HandlerEventQueue : public IEventQueue
{
public:
  bool dispatchEvent(const Event &event) override
  {
    const auto handler = m_handlers.find({event.getType(), event.getTarget()});
    if (handler == m_handlers.end()) {
      return false;
    }
    handler->second(event);
    return true;
  }

  void addHandler(EventTypes type, void *target, const EventHandler &handler) override
  {
    m_handlers[{type, target}] = handler;
  }

  void removeHandler(EventTypes type, void *target) override
  {
    m_handlers.erase({type, target});
  }

  void removeHandlers(void *target) override
  {
    std::erase_if(m_handlers, [target](const auto &entry) { return entry.first.second == target; });
  }

  int loop() override
  {
    return 0;
  }

  void adoptBuffer(IEventQueueBuffer *) override
  {
  }

  bool getEvent(Event &, double) override
  {
    return false;
  }

  void addEvent(Event &&event) override
  {
    added.push_back(event.getType());
    Event::deleteData(event);
  }

  EventQueueTimer *newTimer(double, void *) override
  {
    return nullptr;
  }

  EventQueueTimer *newOneShotTimer(double, void *) override
  {
    return nullptr;
  }

  void deleteTimer(EventQueueTimer *) override
  {
  }

  void waitForReady() const override
  {
  }

  void *getSystemTarget() override
  {
    return this;
  }

  std::vector<EventTypes> added;

private:
  std::map<std::pair<EventTypes, void *>, EventHandler> m_handlers;
};

Client *undereferenceableClient()
{
  // sending a display list never calls through to Client
  return reinterpret_cast<Client *>(0x1);
}

Server *undereferenceableServer()
{
  // the 1.4 and later proxy constructors only store the server
  return reinterpret_cast<Server *>(0x1);
}

QByteArray infoMessage()
{
  LoopbackStream stream;
  ProtocolUtil::writef(&stream, kMsgDInfo, 0, 0, 4000, 1440, 0, 100, 100);
  return stream.takeWritten();
}

QByteArray displaysMessage(const std::vector<DisplayRect> &displays)
{
  HandlerEventQueue events;
  LoopbackStream stream;
  ServerProxy1_9 sender(undereferenceableClient(), &stream, &events);
  sender.sendDisplays(displays);
  return stream.takeWritten();
}

//! The server's proxy for a 1.9 client, fed through its socket.
struct ServerSide
{
  HandlerEventQueue events;
  LoopbackStream *stream = new LoopbackStream;
  ClientProxy1_9 proxy{"MacBook-Air", stream, undereferenceableServer(), &events};

  void receive(const QByteArray &bytes)
  {
    stream->deliver(bytes);
    events.dispatchEvent(Event(EventTypes::StreamInputReady, stream->getEventTarget()));
  }
};

const std::vector<DisplayRect> kMacDisplays = {{0, 0, 1440, 900}, {1440, -270, 2560, 1440}};

} // namespace

void DisplayProtocolTests::initTestCase()
{
  // the 1.8 proxy constructor reads the keyboard layouts through AppUtil::instance()
  static TestAppUtil appUtil;
}

void DisplayProtocolTests::sendDisplays_wireFormat()
{
  const auto expected = "DDSP" + QByteArray::fromHex(
                                     "00000008"
                                     "00000000 00000000 000005a0 00000384"
                                     "000005a0 fffffef2 00000a00 000005a0"
                                 );
  QCOMPARE(displaysMessage(kMacDisplays), expected);
}

void DisplayProtocolTests::sendDisplays_serverReceivesList()
{
  ServerSide server;
  server.receive(infoMessage() + displaysMessage(kMacDisplays));

  QVERIFY(!server.stream->closed());
  QCOMPARE(server.proxy.getDisplays(), kMacDisplays);
}

void DisplayProtocolTests::noDisplayList_serverReportsNone()
{
  ServerSide server;
  server.receive(infoMessage());

  QVERIFY(server.proxy.getDisplays().empty());
}

void DisplayProtocolTests::newDisplayList_serverAnnouncesShapeChange()
{
  ServerSide server;
  server.receive(infoMessage() + displaysMessage(kMacDisplays));

  // a display is unplugged, and the list arrives after the shape
  server.events.added.clear();
  server.receive(displaysMessage({kMacDisplays[0]}));
  QCOMPARE(server.events.added, std::vector<EventTypes>({EventTypes::ComputerShapeChanged}));

  // the same list again changes nothing
  server.events.added.clear();
  server.receive(displaysMessage({kMacDisplays[0]}));
  QVERIFY(server.events.added.empty());
}

void DisplayProtocolTests::invalidDisplayList_serverKeepsConnectionAndPreviousList()
{
  ServerSide server;
  server.receive(infoMessage() + displaysMessage(kMacDisplays));

  // a display with no width is not a display
  server.receive(displaysMessage({{0, 0, 0, 900}}));

  QVERIFY(!server.stream->closed());
  QCOMPARE(server.proxy.getDisplays(), kMacDisplays);
}

void DisplayProtocolTests::displayEndPastInt32_serverKeepsConnectionAndPreviousList_data()
{
  constexpr auto kMax = std::numeric_limits<int32_t>::max();
  QTest::addColumn<DisplayRect>("display");
  QTest::newRow("right edge") << DisplayRect{kMax, 0, 2, 900};
  QTest::newRow("bottom edge") << DisplayRect{0, kMax - 899, 1440, 900};
}

void DisplayProtocolTests::displayEndPastInt32_serverKeepsConnectionAndPreviousList()
{
  QFETCH(DisplayRect, display);
  ServerSide server;
  server.receive(infoMessage() + displaysMessage(kMacDisplays));

  // x + w or y + h does not fit in 32 bits, so no point can be inside it
  server.receive(displaysMessage({kMacDisplays[0], display}));

  QVERIFY(!server.stream->closed());
  QCOMPARE(server.proxy.getDisplays(), kMacDisplays);
}

void DisplayProtocolTests::orderDisplays_leftToRightThenTopToBottom()
{
  const std::vector<DisplayRect> reported = {
      {1440, 0, 1920, 1080}, {0, 900, 1440, 900}, {0, 0, 1440, 900}, {1440, 0, 1920, 1080}
  };
  const std::vector<DisplayRect> expected = {{0, 0, 1440, 900}, {0, 900, 1440, 900}, {1440, 0, 1920, 1080}};

  QCOMPARE(deskflow::orderDisplays(reported), expected);
}

QTEST_MAIN(DisplayProtocolTests)
