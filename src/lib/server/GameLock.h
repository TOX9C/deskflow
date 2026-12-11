/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <optional>
#include <string>
#include <vector>

namespace deskflow::server {

//! The app that owns the foreground window on the server
struct ForegroundApp
{
  std::string exe;            // "valorant.exe", empty when it can't be read
  bool coversMonitor = false; // full screen or borderless on its monitor
};

//! Exe names the user sorted by hand, compared without regard to case
struct GameLockLists
{
  std::vector<std::string> never;
  std::vector<std::string> always;
};

//! The game that holds the cursor lock while \p app is in the foreground, or none.
//! The never list beats the always list, which beats a window that covers its monitor.
std::optional<std::string> gameHoldingLock(const ForegroundApp &app, const GameLockLists &lists);

//! Why the cursor is held on the current computer
struct CursorLock
{
  bool manual = false;                 // toggled by Scroll Lock
  std::optional<std::string> autoGame; // exe name while a game holds the lock

  //! The game only holds the cursor while it is on the primary, so it never traps the cursor on a client
  bool active(bool onPrimary) const
  {
    return manual || (onPrimary && autoGame.has_value());
  }

  //! "manual" or "game: <exe>" while active, none while unlocked
  std::optional<std::string> reason(bool onPrimary) const;
};

} // namespace deskflow::server
