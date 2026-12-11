/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#pragma once

#include "common/Enums.h"
#include "common/Settings.h"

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

//! Whether \p line is the line a core process logs when it starts, which begins a new run in the log
bool isCoreStartLine(const QString &line);

//! How much of the end of a log file lastCursorLockInLog reads at most; the daemon rotates its log at 1 MiB,
//! so this is all of any log file it writes
inline constexpr qint64 kCursorLockLogWindow = 2 * 1024 * 1024;

//! The lock state that the last lock line of the current run announces in the log file at \p logPath,
//! or in \p logPath.1 when the run started before the log was rotated; none when the run logged no lock line
//! or started in a part of the log that is not read
std::optional<CursorLockStatus> lastCursorLockInLog(const QString &logPath);

//! The lock state of the core that logs to \p logPath, as far as its log tells: none unless the core is a server
//! in state Started and its current run has logged its lock state
std::optional<CursorLockStatus>
recoverCursorLock(const QString &logPath, Settings::CoreMode mode, deskflow::core::ProcessState state);

//! The status bar text for \p status, such as "Locked to Windows-PC (game: valorant.exe)", empty while unlocked
QString cursorLockText(const QString &computerName, const CursorLockStatus &status);

} // namespace deskflow::gui
