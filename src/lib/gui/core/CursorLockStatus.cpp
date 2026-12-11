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

std::optional<CursorLockStatus> lastCursorLockInLog(const QString &logPath)
{
  // enough for the last few hundred lines of an INFO log
  constexpr qint64 kTailBytes = 64 * 1024;

  QFile log(logPath);
  if (!log.open(QIODevice::ReadOnly)) {
    return std::nullopt;
  }
  const auto start = std::max<qint64>(0, log.size() - kTailBytes);
  log.seek(start);
  auto lines = QString::fromUtf8(log.readAll()).split(QLatin1Char('\n'));
  if (start > 0) {
    lines.removeFirst(); // the end of a line that began before the tail
  }

  for (auto line = lines.crbegin(); line != lines.crend(); ++line) {
    if (auto lock = parseCursorLockLine(*line); lock.has_value()) {
      return lock;
    }
  }
  return std::nullopt;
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
