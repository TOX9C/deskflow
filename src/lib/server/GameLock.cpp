/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "server/GameLock.h"

#include <algorithm>
#include <cctype>

namespace deskflow::server {

namespace {

bool sameExe(const std::string &a, const std::string &b)
{
  return std::ranges::equal(a, b, [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}

bool listed(const std::string &exe, const std::vector<std::string> &list)
{
  return std::ranges::any_of(list, [&exe](const std::string &entry) { return sameExe(exe, entry); });
}

} // namespace

std::optional<std::string> gameHoldingLock(const ForegroundApp &app, const GameLockLists &lists)
{
  if (listed(app.exe, lists.never)) {
    return std::nullopt;
  }
  if (listed(app.exe, lists.always)) {
    return app.exe;
  }
  if (app.coversMonitor) {
    return app.exe.empty() ? "unknown app" : app.exe;
  }
  return std::nullopt;
}

std::optional<std::string> CursorLock::reason(bool onPrimary) const
{
  if (manual) {
    return "manual";
  }
  if (onPrimary && autoGame.has_value()) {
    return "game: " + *autoGame;
  }
  return std::nullopt;
}

} // namespace deskflow::server
