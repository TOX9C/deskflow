/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/ClientProxy1_9.h"

#include "base/Event.h"
#include "base/IEventQueue.h"
#include "base/Log.h"
#include "deskflow/ProtocolTypes.h"
#include "deskflow/ProtocolUtil.h"

#include <cstring>

ClientProxy1_9::ClientProxy1_9(
    const std::string &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events
)
    : ClientProxy1_8(name, adoptedStream, server, events),
      m_events(events)
{
}

std::vector<deskflow::DisplayRect> ClientProxy1_9::getDisplays() const
{
  return m_displays;
}

bool ClientProxy1_9::parseMessage(const uint8_t *code)
{
  if (memcmp(code, kMsgDDisplays, 4) == 0) {
    return recvDisplays();
  }
  return ClientProxy1_8::parseMessage(code);
}

bool ClientProxy1_9::recvDisplays()
{
  std::vector<uint32_t> values;
  if (!ProtocolUtil::readf(getStream(), kMsgDDisplays + 4, &values)) {
    return false;
  }

  auto displays = deskflow::decodeDisplays(values);
  if (!displays) {
    LOG_WARN("ignored invalid display list from \"%s\"", getName().c_str());
    return true;
  }

  if (*displays == m_displays) {
    return true;
  }

  m_displays = std::move(*displays);
  m_events->addEvent(Event(EventTypes::ComputerShapeChanged, getEventTarget()));
  LOG_DEBUG("received %zu displays from \"%s\"", m_displays.size(), getName().c_str());
  for (std::size_t i = 0; i < m_displays.size(); ++i) {
    const auto &display = m_displays[i];
    LOG_DEBUG(
        "display %zu of \"%s\": %d,%d %dx%d", i + 1, getName().c_str(), display.x, display.y, display.w, display.h
    );
  }
  return true;
}
