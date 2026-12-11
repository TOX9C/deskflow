/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include <QString>

#include <optional>

namespace deskflow::gui {

//! Whether the server holds the cursor on its own computer, and why
struct CursorLockStatus
{
  bool locked = false;
  QString reason; // "manual" or "game: valorant.exe", empty when unknown or unlocked

  bool operator==(const CursorLockStatus &) const = default;
};

//! The lock state that a core log line announces, or none when the line is about something else
std::optional<CursorLockStatus> parseCursorLockLine(const QString &line);

//! How much of the end of a log file lastCursorLockInLog reads
inline constexpr qint64 kCursorLockLogWindow = 64 * 1024;

//! The lock state that the last lock line near the end of the log file at \p logPath announces,
//! or none when that part of the file has no lock line
std::optional<CursorLockStatus> lastCursorLockInLog(const QString &logPath);

//! The status bar text for \p status, such as "Locked to Windows-PC (game: valorant.exe)", empty while unlocked
QString cursorLockText(const QString &computerName, const CursorLockStatus &status);

} // namespace deskflow::gui
