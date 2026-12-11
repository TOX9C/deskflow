/*
 * Deskflow -- mouse and keyboard sharing utility
 * SPDX-FileCopyrightText: (C) 2026 Deskflow Developers
 * SPDX-License-Identifier: GPL-2.0-only WITH LicenseRef-OpenSSL-Exception
 */

#include "CursorLockStatus.h"

#include <QCoreApplication>
#include <QFile>
#include <QRegularExpression>

#include <algorithm>

namespace deskflow::gui {

std::optional<CursorLockStatus> parseCursorLockLine(const QString &line)
{
  // written by Server::publishCursorLock
  static const QRegularExpression locked(QStringLiteral(R"(cursor locked to current computer(?: \((.*)\))?\s*$)"));
  static const QRegularExpression unlocked(QStringLiteral(R"(cursor unlocked from current computer\s*$)"));

  if (const auto match = locked.match(line); match.hasMatch()) {
    return CursorLockStatus{true, match.captured(1)};
  }
  if (unlocked.match(line).hasMatch()) {
    return CursorLockStatus{};
  }
  return std::nullopt;
}

bool isCoreStartLine(const QString &line)
{
  // written by App::run
  static const QRegularExpression start(QStringLiteral(R"(\bstarting core\s*$)"));
  return start.match(line).hasMatch();
}

std::optional<CursorLockStatus> lastCursorLockInLog(const QString &logPath)
{
  QFile log(logPath);
  if (!log.open(QIODevice::ReadOnly)) {
    return std::nullopt;
  }
  const auto start = std::max<qint64>(0, log.size() - kCursorLockLogWindow);
  // reading from the byte before the window keeps its first line when that line starts the window
  log.seek(std::max<qint64>(0, start - 1));
  auto text = log.readAll();
  if (start > 0) {
    text.remove(0, text.indexOf('\n') + 1);
  }
  const auto lines = QString::fromUtf8(text).split(QLatin1Char('\n'));

  for (auto line = lines.crbegin(); line != lines.crend(); ++line) {
    if (auto lock = parseCursorLockLine(*line); lock.has_value()) {
      return lock;
    }
    if (isCoreStartLine(*line)) {
      return std::nullopt; // the lines before are from an earlier run
    }
  }
  return std::nullopt;
}

std::optional<CursorLockStatus>
recoverCursorLock(const QString &logPath, Settings::CoreMode mode, deskflow::core::ProcessState state)
{
  // only a server locks the cursor, and the lock lines of a server that stopped tell of no lock now
  if (mode != Settings::CoreMode::Server || state != deskflow::core::ProcessState::Started) {
    return std::nullopt;
  }
  return lastCursorLockInLog(logPath);
}

QString cursorLockText(const QString &computerName, const CursorLockStatus &status)
{
  if (!status.locked) {
    return {};
  }
  if (status.reason.isEmpty()) {
    return QCoreApplication::translate("CursorLockStatus", "Locked to %1").arg(computerName);
  }
  return QCoreApplication::translate("CursorLockStatus", "Locked to %1 (%2)").arg(computerName, status.reason);
}

} // namespace deskflow::gui
