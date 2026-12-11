/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "server/ClientProxy1_8.h"

#include <vector>

//! Proxy for client implementing protocol version 1.9
class ClientProxy1_9 : public ClientProxy1_8
{
public:
  ClientProxy1_9(const std::string &name, deskflow::IStream *adoptedStream, Server *server, IEventQueue *events);
  ~ClientProxy1_9() override = default;

  std::vector<deskflow::DisplayRect> getDisplays() const override;

protected:
  bool parseMessage(const uint8_t *code) override;

private:
  bool recvDisplays();

  std::vector<deskflow::DisplayRect> m_displays;
  IEventQueue *m_events;
};
